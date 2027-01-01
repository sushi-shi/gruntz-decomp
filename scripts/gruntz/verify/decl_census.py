"""gruntz.verify.decl_census - every project declaration and where it is used.

One libclang pass over every project translation unit, shared by
`gruntz verify globals` and `gruntz verify names`.  Only cursors whose
top-level declaration sits in `src/` or `include/` are walked, so the SDK and
vendor headers cost a parse and nothing else.

A declaration is recorded at the place its NAME is written.  A name a macro
argument carries is written at the macro call; a name a macro body produces
(`DECLARE_MESSAGE_MAP`'s `messageMap`) is written nowhere in the project and
is marked `spelled=False`.

    census(jobs=N) -> Census(decls, uses, includers, errors, notes)
"""

from __future__ import annotations

import ctypes
import hashlib
from collections import defaultdict
from pathlib import Path
from typing import NamedTuple

from gruntz.core.paths import REPO
from gruntz.verify import census as shared
from gruntz.verify import tu_store
from gruntz.verify.constants import _flags, _require_cl_mode, _source_path
from gruntz.verify.srcscan import blank_comments

PROJECT_ROOTS = ("src/", "include/")
HEADER_SUFFIXES = (".h", ".hpp", ".inl")
ACCESSOR_PREFIXES = ("Get", "Set", "Is", "Has")


class Decl(NamedTuple):
    usr: str
    kind: str          # class struct union enum enumerator field method
                       # function variable typedef macro namespace
    name: str
    qualified: str
    file: str          # repo-relative file the name is written in
    offset: int
    line: int
    definition: bool
    spelled: bool      # the name's own token is at (file, offset)
    facts: tuple       # sorted (key, value) pairs; see _scan_tu

    def fact(self, key: str, default: str = "") -> str:
        for name, value in self.facts:
            if name == key:
                return value
        return default


class Census(NamedTuple):
    decls: list            # every Decl site, deduplicated
    uses: dict             # usr -> {(file, offset)} of references
    includers: dict        # project header -> {translation unit source}
    errors: list
    notes: list


def is_header(path: str) -> bool:
    return path.endswith(HEADER_SUFFIXES)


#: A definition's text is kept as it is up to this length; the digest stands for
#: a longer one (a table of numbers).
TEXT_LIMIT = 4096


def text_digest(text: str) -> str:
    return hashlib.sha1(text.encode("utf-8", "replace")).hexdigest()[:12]


def _scan_tu(payload):
    entry, repo_text = payload
    repo = Path(repo_text)
    import clang.cindex as cidx
    K = cidx.CursorKind
    lib = cidx.conf.lib

    path = _source_path(entry, repo)
    args = _flags(entry) + ["-DGRUNTZ_EMIT_META"]
    try:
        _require_cl_mode(args)
    except RuntimeError as exc:
        return None, f"{path}: {exc}"
    try:
        tu = cidx.Index.create().parse(
            str(path), args=args,
            options=cidx.TranslationUnit.PARSE_DETAILED_PROCESSING_RECORD)
    except cidx.TranslationUnitLoadError as exc:
        return None, f"{path}: libclang could not load TU: {exc}"
    errors = [d for d in tu.diagnostics if d.severity >= cidx.Diagnostic.Error]
    if errors:
        return None, f"{path}: parse error: {errors[0]}"

    lib.clang_getSpellingLocation.argtypes = lib.clang_getInstantiationLocation.argtypes
    main = str(path.relative_to(repo))
    relative: dict[str, str | None] = {}
    sources: dict[str, bytes] = {}

    def project(name: str):
        if name not in relative:
            try:
                rel = str(Path(name).resolve().relative_to(repo))
            except ValueError:
                rel = None
            relative[name] = rel if rel and rel.startswith(PROJECT_ROOTS) else None
        return relative[name]

    def text_at(rel: str, offset: int, length: int) -> bytes:
        if rel not in sources:
            sources[rel] = (repo / rel).read_bytes()
        return sources[rel][offset:offset + length]

    def written(node, name: str):
        """(file, offset, line, spelled) of where `name` is written."""
        location = node.location
        handle, line, column, offset = (cidx.c_object_p(), ctypes.c_uint(),
                                        ctypes.c_uint(), ctypes.c_uint())
        lib.clang_getSpellingLocation(location, ctypes.byref(handle),
                                      ctypes.byref(line), ctypes.byref(column),
                                      ctypes.byref(offset))
        if handle:
            rel = project(cidx.File(handle).name)
            if rel is not None and text_at(rel, offset.value, len(name)) == name.encode():
                return rel, offset.value, line.value, True
        rel = project(location.file.name) if location.file else None
        if rel is None:
            return None
        spelled = text_at(rel, location.offset, len(name)) == name.encode()
        return rel, location.offset, location.line, spelled

    def source_text(node) -> str:
        """The declaration as written, comments and layout aside. Read from
        the file: a declaration that starts with a macro (`DATA(...)`) has no
        tokens of its own."""
        start, end = node.extent.start, node.extent.end
        if start.file is None or end.file is None or start.file.name != end.file.name:
            return " ".join(token.spelling for token in node.get_tokens())
        rel = project(start.file.name)
        if rel is None or end.offset <= start.offset:
            return " ".join(token.spelling for token in node.get_tokens())
        text = text_at(rel, start.offset, end.offset - start.offset)
        return " ".join(blank_comments(text.decode("latin-1")).split())

    def qualified(node) -> str:
        parts = []
        cursor = node
        while cursor is not None and cursor.kind != K.TRANSLATION_UNIT:
            name = "" if cursor.is_anonymous() else cursor.spelling
            if name and cursor.kind in FUNCTIONS and cursor is not node:
                name += "()"
            if name:
                parts.append(name)
            cursor = cursor.semantic_parent
        return "::".join(reversed(parts))

    FUNCTIONS = {K.FUNCTION_DECL, K.CXX_METHOD, K.CONSTRUCTOR, K.DESTRUCTOR,
                 K.CONVERSION_FUNCTION, K.FUNCTION_TEMPLATE}
    RECORDS = {K.CLASS_DECL: "class", K.STRUCT_DECL: "struct",
               K.UNION_DECL: "union", K.CLASS_TEMPLATE: "class"}
    REFERENCES = {K.DECL_REF_EXPR, K.MEMBER_REF_EXPR, K.TYPE_REF, K.TEMPLATE_REF,
                  K.MEMBER_REF, K.NAMESPACE_REF}
    TRANSPARENT = {K.UNEXPOSED_EXPR, K.PAREN_EXPR}

    polymorphic_cache: dict[str, bool] = {}
    external_methods: dict[str, frozenset] = {}

    def bases(record):
        for child in record.get_children():
            if child.kind == K.CXX_BASE_SPECIFIER:
                base = child.type.get_declaration()
                definition = base.get_definition() if base is not None else None
                if definition is not None:
                    yield definition

    def polymorphic(record) -> bool:
        usr = record.get_usr()
        if usr not in polymorphic_cache:
            polymorphic_cache[usr] = False
            polymorphic_cache[usr] = any(
                child.kind in (K.CXX_METHOD, K.DESTRUCTOR) and child.is_virtual_method()
                for child in record.get_children()) or any(
                polymorphic(base) for base in bases(record))
        return polymorphic_cache[usr]

    def sdk_methods(record) -> frozenset:
        """Method names the SDK bases of `record` declare."""
        usr = record.get_usr()
        if usr not in external_methods:
            external_methods[usr] = frozenset()
            names = set()
            for base in bases(record):
                location = base.location.file
                if location is not None and project(location.name) is None:
                    names.update(child.spelling for child in base.get_children()
                                 if child.kind == K.CXX_METHOD)
                names.update(sdk_methods(base))
            external_methods[usr] = frozenset(names)
        return external_methods[usr]

    def unwrap(node):
        while node.kind in TRANSPARENT:
            children = list(node.get_children())
            if len(children) != 1:
                break
            node = children[0]
        return node

    def own_field(node):
        """The field of `this` an expression names directly, else ''."""
        node = unwrap(node)
        if node.kind != K.MEMBER_REF_EXPR or node.referenced is None \
                or node.referenced.kind != K.FIELD_DECL:
            return ""
        children = [unwrap(child) for child in node.get_children()]
        if children and children[0].kind != K.CXX_THIS_EXPR:
            return ""
        return node.referenced.spelling

    def accessor_facts(node) -> dict:
        if not node.spelling.startswith(ACCESSOR_PREFIXES):
            return {}
        body = next((child for child in node.get_children()
                     if child.kind == K.COMPOUND_STMT), None)
        if body is None:
            return {}
        statements = list(body.get_children())
        if len(statements) != 1:
            return {}
        statement = statements[0]
        if statement.kind == K.RETURN_STMT:
            values = list(statement.get_children())
            field = own_field(values[0]) if len(values) == 1 else ""
            return {"returns": field} if field else {}
        if statement.kind == K.BINARY_OPERATOR and statement.spelling == "=":
            left, right = list(statement.get_children())
            field, value = own_field(left), unwrap(right)
            if field and value.kind == K.DECL_REF_EXPR and value.referenced is not None \
                    and value.referenced.kind == K.PARM_DECL:
                return {"sets": field}
        return {}

    def string_value(node):
        """The one string literal an initializer consists of, else None."""
        for child in node.get_children():
            if not child.kind.is_expression():
                continue
            child = unwrap(child)
            if child.kind == K.STRING_LITERAL:
                text = child.spelling
                if text.startswith('"') and text.endswith('"'):
                    return text[1:-1]
            return None
        return None

    decls: set = set()
    uses: set = set()

    def record(node, kind: str, name: str, definition: bool, facts: dict,
               qualified_name: str = ""):
        site = written(node, name)
        if site is None:
            return
        rel, offset, line, spelled = site
        decls.add(Decl(node.get_usr(), kind, name, qualified_name or qualified(node),
                       rel, offset, line, definition, spelled,
                       tuple(sorted((key, str(value)) for key, value in facts.items()))))

    def variable(node, function):
        name = node.spelling
        if not name:
            return
        storage = node.storage_class.name.lower()
        parent = node.semantic_parent
        if function is not None:
            if storage == "extern":
                scope = "block-extern"
            elif storage == "static":
                scope = "function"
            else:
                return                         # an automatic local
        elif parent is not None and parent.kind in RECORDS:
            scope = "class"
        elif parent is not None and parent.kind == K.NAMESPACE:
            scope = "namespace"
        else:
            scope = "file"
        children = list(node.get_children())
        annotation = next((child.spelling for child in children
                           if child.kind == K.ANNOTATE_ATTR
                           and child.spelling.startswith("data:")), "")
        ty = node.type
        canonical = ty.get_canonical()
        facts = {"scope": scope, "storage": storage,
                 "linkage": node.linkage.name.lower(), "type": ty.spelling}
        if ty.is_const_qualified() or (
                canonical.kind == cidx.TypeKind.CONSTANTARRAY
                and canonical.get_array_element_type().is_const_qualified()):
            facts["const"] = 1
        if canonical.kind in (cidx.TypeKind.CONSTANTARRAY, cidx.TypeKind.INCOMPLETEARRAY,
                              cidx.TypeKind.RECORD, cidx.TypeKind.POINTER):
            facts["aggregate"] = canonical.kind.name.lower()
        if any(child.kind.is_expression() for child in children):
            facts["init"] = 1
        if annotation:
            facts["data"] = annotation[len("data:"):].lower()
        mangled = node.mangled_name
        if mangled:
            facts["mangled"] = mangled
        if function is not None:
            facts["function"] = qualified(function)
        definition = node.is_definition()
        if scope == "class":
            # `T Class<Arg>::member;` at file scope is cl 5.0's spelling of a
            # specialization's definition; clang reads a declaration.
            lexical = node.lexical_parent
            if lexical is None or lexical.kind not in RECORDS:
                definition = True
            if parent.displayname != parent.spelling:
                facts["owner"] = qualified(parent).rsplit(parent.spelling, 1)[0] \
                    + parent.displayname
        if definition:
            text = source_text(node)
            facts["text"] = text_digest(text)
            if len(text) <= TEXT_LIMIT:
                facts["spelled"] = text
            literal = string_value(node)
            if literal is not None:
                facts["string"] = literal
        record(node, "variable", name, definition, facts)

    def declaration(node, function):
        kind = node.kind
        name = node.spelling
        if kind in RECORDS:
            if name and node.is_definition() and not node.is_anonymous():
                facts = {"key": RECORDS[kind]}
                if kind == K.CLASS_TEMPLATE:
                    facts["template"] = 1
                if polymorphic(node):
                    facts["polymorphic"] = 1
                record(node, RECORDS[kind], name, True, facts)
        elif kind == K.ENUM_DECL:
            if name and node.is_definition() and not node.is_anonymous():
                record(node, "enum", name, True, {})
        elif kind == K.ENUM_CONSTANT_DECL:
            record(node, "enumerator", name, True, {"value": node.enum_value})
        elif kind == K.FIELD_DECL:
            if name:
                record(node, "field", name, True, {"type": node.type.spelling})
        elif kind in (K.CXX_METHOD, K.FUNCTION_DECL, K.FUNCTION_TEMPLATE):
            if not name or name.startswith("operator") or function is not None:
                return
            facts = {}
            parent = node.semantic_parent
            is_method = parent is not None and parent.kind in RECORDS
            if is_method:
                if node.is_virtual_method():
                    facts["virtual"] = 1
                if name in sdk_methods(parent):
                    facts["sdk"] = 1
                if node.is_definition():
                    facts.update(accessor_facts(node))
            elif node.storage_class.name == "STATIC":
                facts["static"] = 1
            mangled = node.mangled_name
            if mangled:
                facts["mangled"] = mangled
            pin = next((child.spelling for child in node.get_children()
                        if child.kind == K.ANNOTATE_ATTR
                        and child.spelling.startswith("mfc-map:")), "")
            if pin:
                table, _, entries = pin[len("mfc-map:"):].partition(" entries:")
                facts["mfc_map"] = f"{table},{entries}"
            record(node, "method" if is_method else "function", name,
                   node.is_definition(), facts)
        elif kind == K.VAR_DECL:
            variable(node, function)
        elif kind in (K.TYPEDEF_DECL, K.TYPE_ALIAS_DECL):
            if name and function is None:
                record(node, "typedef", name, True, {})
        elif kind == K.NAMESPACE:
            if name:
                record(node, "namespace", name, True, {})

    def reference(node):
        target = node.referenced
        if target is None or target.location.file is None:
            return
        if project(target.location.file.name) is None:
            return
        location = node.location
        if location.file is None:
            return
        rel = project(location.file.name)
        if rel is None:
            return
        usr = target.get_usr()
        if usr:
            uses.add((usr, rel, location.offset))

    def walk(node, function):
        kind = node.kind
        if kind in REFERENCES:
            reference(node)
        elif kind.is_declaration():
            declaration(node, function)
        inner = node if kind in FUNCTIONS else function
        for child in node.get_children():
            walk(child, inner)

    for top in tu.cursor.get_children():
        location = top.location
        if location.file is None or project(location.file.name) is None:
            continue
        kind = top.kind
        if kind == K.INCLUSION_DIRECTIVE:
            continue
        if kind == K.MACRO_DEFINITION:
            name = top.spelling
            tokens = [token.spelling for token in top.get_tokens()]
            if len(tokens) < 2:
                continue                       # an include guard or a bare flag
            facts = {}
            if len(tokens) == 2 and tokens[1].startswith('"') and tokens[1].endswith('"'):
                facts["string"] = tokens[1][1:-1]
            if lib.clang_Cursor_isMacroFunctionLike(top):
                facts["function_like"] = 1
            record(top, "macro", name, True, facts, name)
            continue
        if kind == K.MACRO_INSTANTIATION:
            reference(top)
            continue
        walk(top, None)

    headers = sorted({rel for rel in (project(inclusion.include.name)
                                      for inclusion in tu.get_includes())
                      if rel is not None and is_header(rel)})
    return (main, sorted(decls), sorted(uses), headers), None


def census(*, cdb: Path = shared.CDB, repo: Path = REPO, jobs: int = 1,
           entries=None) -> Census:
    notes: list = []
    if entries is None:
        entries, notes, fatal = shared.project_entries(cdb, repo=repo)
        if fatal:
            return Census([], {}, {}, [fatal], notes)
    before = shared.source_stamp(repo)
    work = [tu_store.Job(tu_store.source_of(entry), _flags(entry),
                         (entry, str(repo.resolve()))) for entry in entries]
    decls: set = set()
    uses: dict = defaultdict(set)
    includers: dict = defaultdict(set)
    errors = []
    scanned = tu_store.scan(
        "declarations", _scan_tu, work, processes=jobs, failed=lambda r: r[1],
        modules=("verify/decl_census.py", "verify/constants.py",
                 "verify/srcscan.py")) if repo == REPO else \
        shared.run_pool(_scan_tu, [job.payload for job in work], jobs)
    for result, error in scanned:
        if error:
            errors.append(error)
            continue
        main, unit_decls, unit_uses, headers = result
        decls.update(unit_decls)
        for usr, rel, offset in unit_uses:
            uses[usr].add((rel, offset))
        for header in headers:
            includers[header].add(main)
    if shared.source_stamp(repo) != before:
        errors.append("project source changed during the declaration census; "
                      "rerun on a stable tree")
    return Census(sorted(decls), dict(uses), dict(includers), errors, notes)


def cached_census(*, jobs: int = 1, use_cache: bool = True) -> Census:
    """The census of this checkout, reused while its sources are unchanged."""
    extra = (shared.file_signature(shared.CDB),
             shared.file_signature(REPO / "config/units.toml"),
             shared.file_signature(Path(__file__)))

    def compute():
        return census(jobs=jobs)

    result = shared.cached("decl_census", compute, extra=extra, use_cache=use_cache)
    return Census(*result)
