"""gruntz.verify.constants - AST-backed bare numeric constant census.

This is deliberately a standalone audit rather than a default build tier: it
parses every project translation unit.  The report is derived under build/gen
and separates all genuinely numeric source spellings from the small set whose
context proves a semantic replacement:

  * integer zero implicitly converted to a pointer -> NULL
  * integer zero/one used as bool, Win32 BOOL, or project b32 -> false/true
  * integer equality whose other direct operand is an enum with one uniquely
    named value -> member

Everything else remains a review row.  AST-derived review groups separate call
arguments, bitwise/packing expressions, comparisons, arithmetic, array access,
and initializer payloads without claiming a semantic replacement.  In
particular, the scanner never calls an integer status, index, serialized width,
mask, table payload, or arithmetic identity a boolean merely because its value
is zero or one.

    gruntz verify constants             # census + derived TSV
    gruntz verify constants -v          # print every proven replacement
    gruntz verify constants --fix       # apply only compiler-proven replacements
    gruntz verify constants --gate      # nonzero while proven sites remain

The review of everything else is kept in `config/reviews/constants.tsv`, one
row per destination group (gruntz.verify.constants_ledger):

    gruntz verify constants --ledger                  # report against the list
    gruntz verify constants --ledger --extend-ledger  # rewrite the list
    gruntz verify constants --ledger --gate           # list out of step: exit 1
    gruntz verify constants --todo --file F           # pending rows of one file
    gruntz verify constants --stats                   # totals of the list
"""

from __future__ import annotations

import argparse
import multiprocessing
import re
import sys
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from dataclasses import asdict, dataclass, fields
from pathlib import Path

from gruntz.core.paths import BUILD, REPO
from gruntz.manifest import unit_name
from gruntz.verify.srcscan import blank_comments
from gruntz.verify.constant_context import semantic_destination


CDB = BUILD / "clangd/compile_commands.json"
REPORT = BUILD / "gen/bare_constants.tsv"
_NUMBER = re.compile(rb"(?:0[xX][0-9A-Fa-f]+|[0-9]+)(?:[uUlL]*)(?![A-Za-z0-9_.])")
_SUFFIX = re.compile(r"[uUlL]+$")
_BOOLEAN_TYPE_SPELLINGS = {"BOOL", "b32"}
_LEGACY_BOOLEAN = re.compile(r"\b(?:FALSE|TRUE)\b")
_STRING = re.compile(r'"(?:\\[\s\S]|[^"\\\n])*"')
_CHAR = re.compile(r"'(?:\\[\s\S]|[^'\\\n])*'")
_SOURCE_EXTENSIONS = {".cpp", ".cc", ".cxx", ".c", ".h", ".hpp", ".inl", ".rc"}


def _blank_literal(match):
    return "".join("\n" if char == "\n" else " " for char in match.group())


@dataclass(frozen=True)
class Site:
    file: str
    line: int
    column: int
    offset: int
    function: str
    scope: str
    spelling: str
    value: int | None
    classification: str
    replacement: str
    context_type: str
    review_group: str
    review_context: str
    reason: str
    context_key: str = ""
    context_label: str = ""
    coverage: str = "ast"
    traits: str = ""        # machine facts of the site, comma-joined
    dest_type: str = ""     # the destination's declared type

    @property
    def proven(self) -> bool:
        return self.classification in {"null-pointer", "boolean", "enum"}


def _flags(entry: dict) -> list[str]:
    args = list(entry.get("arguments") or entry["command"].split())
    src = entry["file"]
    out = ["--driver-mode=cl"]
    for arg in args[1:]:
        if arg == "/c" or arg == src or arg.endswith(src):
            continue
        out.append(arg)
    return out


def _require_cl_mode(args: list[str]) -> None:
    if "--driver-mode=cl" not in args:
        raise RuntimeError("constant audit requires --driver-mode=cl; without "
                           "it libclang silently misreads /imsvc and returns "
                           "a false-low census")


def _source_path(entry: dict, repo: Path) -> Path:
    path = Path(entry["file"])
    if not path.is_absolute():
        path = Path(entry.get("directory") or repo) / path
    return path.resolve()


def _raw_number(path: Path, offset: int, cache: dict[Path, bytes]):
    if path not in cache:
        cache[path] = path.read_bytes()
    raw = cache[path]
    if offset < 0 or offset >= len(raw):
        return None
    if offset and (chr(raw[offset - 1]).isalnum() or raw[offset - 1] in b"_."):
        return None
    match = _NUMBER.match(raw, offset)
    if match is None:
        return None
    spelling = match.group().decode("ascii")
    body = _SUFFIX.sub("", spelling)
    try:
        value = int(body, 8 if len(body) > 1 and body.startswith("0")
                    and not body.lower().startswith("0x") else 0)
    except ValueError:
        value = None
    return spelling, value


def _scope(cidx, stack) -> tuple[str, str]:
    function_kinds = {
        cidx.CursorKind.FUNCTION_DECL,
        cidx.CursorKind.CXX_METHOD,
        cidx.CursorKind.CONSTRUCTOR,
        cidx.CursorKind.DESTRUCTOR,
        cidx.CursorKind.CONVERSION_FUNCTION,
        cidx.CursorKind.FUNCTION_TEMPLATE,
    }
    function = next((node for node in reversed(stack)
                     if node.kind in function_kinds), None)
    if any(node.kind == cidx.CursorKind.ENUM_DECL for node in stack):
        return "named-enum-definition", function.spelling if function else ""
    if function is not None:
        return "function-body", function.displayname or function.spelling
    if any(node.kind == cidx.CursorKind.VAR_DECL for node in stack):
        return "data-initializer-or-extent", ""
    if any(node.kind == cidx.CursorKind.FIELD_DECL for node in stack):
        return "field-or-class-extent", ""
    return "other-declaration", ""


def _explicit_cast_ancestor(cidx, stack) -> bool:
    kinds = {
        cidx.CursorKind.CSTYLE_CAST_EXPR,
        cidx.CursorKind.CXX_STATIC_CAST_EXPR,
        cidx.CursorKind.CXX_REINTERPRET_CAST_EXPR,
        cidx.CursorKind.CXX_CONST_CAST_EXPR,
        cidx.CursorKind.CXX_DYNAMIC_CAST_EXPR,
        cidx.CursorKind.CXX_FUNCTIONAL_CAST_EXPR,
    }
    transparent = {
        cidx.CursorKind.PAREN_EXPR,
        cidx.CursorKind.UNEXPOSED_EXPR,
        cidx.CursorKind.UNARY_OPERATOR,
    }
    for node in reversed(stack):
        if node.kind in transparent:
            continue
        return node.kind in kinds
    return False


def _enum_values(cidx, declaration) -> dict[int, set[str]]:
    """value -> enumerator names of one enum declaration."""
    out: dict[int, set[str]] = {}
    for node in declaration.get_children():
        if node.kind == cidx.CursorKind.ENUM_CONSTANT_DECL:
            out.setdefault(node.enum_value, set()).add(node.spelling)
    return out


def _enum_table(cidx, ty, cache: dict) -> dict[int, set[str]]:
    """The enumerators of enum type `ty`; `cache` keeps one table per enum."""
    declaration = ty.get_canonical().get_declaration()
    usr = declaration.get_usr() or declaration.spelling
    if usr not in cache:
        cache[usr] = _enum_values(cidx, declaration)
    return cache[usr]


def _same_cursor(left, right) -> bool:
    left_file = left.location.file
    right_file = right.location.file
    return (left.kind == right.kind
            and left_file is not None and right_file is not None
            and left_file.name == right_file.name
            and left.location.offset == right.location.offset)


def _comparison_sibling(cidx, literal, stack):
    """Return the other direct operand of an equality containing *literal*.

    Parentheses and Clang's implicit-expression wrappers do not change which
    operand owns the literal.  Any real expression on the path does: a zero in
    ``LoadConfig(kind) == 0`` is a call argument, not an equality operand.
    """
    transparent = {
        cidx.CursorKind.PAREN_EXPR,
        cidx.CursorKind.UNEXPOSED_EXPR,
    }
    for pos in range(len(stack) - 1, -1, -1):
        binary = stack[pos]
        if binary.kind != cidx.CursorKind.BINARY_OPERATOR:
            continue
        path = stack[pos + 1:]
        if any(node.kind not in transparent for node in path):
            return None
        if binary.spelling not in ("==", "!="):
            return None
        owner = path[0] if path else literal
        children = list(binary.get_children())
        if len(children) != 2:
            return None
        if _same_cursor(children[0], owner):
            return children[1]
        if _same_cursor(children[1], owner):
            return children[0]
        return None
    return None


def _direct_operand_type(cidx, operand):
    """Recover an operand's semantic type without entering its subexpressions."""
    transparent = {
        cidx.CursorKind.PAREN_EXPR,
        cidx.CursorKind.UNEXPOSED_EXPR,
    }
    node = operand
    while True:
        ty = node.type
        canonical = ty.get_canonical()
        if (canonical.kind in (cidx.TypeKind.ENUM, cidx.TypeKind.BOOL)
                or _type_spelling(ty) in _BOOLEAN_TYPE_SPELLINGS):
            return ty
        if node.kind not in transparent:
            return ty
        children = list(node.get_children())
        if len(children) != 1:
            return ty
        node = children[0]


def _binary_enum_context(cidx, literal, stack, enum_values):
    sibling = _comparison_sibling(cidx, literal, stack)
    if sibling is None:
        return None
    ty = _direct_operand_type(cidx, sibling)
    canonical = ty.get_canonical()
    if canonical.kind == cidx.TypeKind.ENUM:
        spelling = ty.spelling or canonical.spelling
        return spelling, _enum_table(cidx, ty, enum_values)
    return None


def _binary_bool_context(cidx, literal, stack):
    sibling = _comparison_sibling(cidx, literal, stack)
    if sibling is None:
        return None
    ty = _direct_operand_type(cidx, sibling)
    if _semantic_type_role(cidx, ty) == "boolean":
        return ty.spelling or "bool"
    return None


def _type_spelling(ty) -> str:
    return re.sub(r"\b(?:const|volatile)\b", "", ty.spelling).strip()


def _semantic_type_role(cidx, ty):
    canonical = ty.get_canonical()
    if canonical.kind in (cidx.TypeKind.POINTER, cidx.TypeKind.MEMBERPOINTER):
        return "pointer"
    if (canonical.kind == cidx.TypeKind.BOOL
            or _type_spelling(ty) in _BOOLEAN_TYPE_SPELLINGS):
        return "boolean"
    return None


def _typed_value_classification(cidx, value, ty, null_available, reason):
    role = _semantic_type_role(cidx, ty)
    if value == 0 and role == "pointer":
        if not null_available:
            return ("numeric", "", ty.spelling,
                    "pointer context, but NULL is not visible in this TU")
        return "null-pointer", "NULL", ty.spelling, reason
    if value in (0, 1) and role == "boolean":
        return ("boolean", "true" if value else "false", ty.spelling or "bool",
                reason)
    return None


def _direct_value_path(cidx, node, literal) -> bool:
    """Whether *literal* is the value of *node*, not nested computation/input."""
    if _same_cursor(node, literal):
        return True
    if not _cursor_contains(node, literal):
        return False
    transparent = {
        cidx.CursorKind.PAREN_EXPR,
        cidx.CursorKind.UNEXPOSED_EXPR,
    }
    if node.kind in transparent:
        children = list(node.get_children())
        return len(children) == 1 and _direct_value_path(cidx, children[0], literal)
    if node.kind == cidx.CursorKind.CONDITIONAL_OPERATOR:
        children = list(node.get_children())
        if len(children) != 3 or _cursor_contains(children[0], literal):
            return False
        return any(_cursor_contains(branch, literal)
                   and _direct_value_path(cidx, branch, literal)
                   for branch in children[1:])
    return False


def _expected_semantic_context(cidx, literal, stack):
    """Return the expected type when the literal is a direct semantic value."""
    for pos in range(len(stack) - 1, -1, -1):
        node = stack[pos]
        if node.kind == cidx.CursorKind.CONDITIONAL_OPERATOR:
            if _direct_value_path(cidx, node, literal):
                return node.type, "conditional result"
            return None

        if node.kind == cidx.CursorKind.CALL_EXPR:
            args = list(node.get_arguments())
            target = node.referenced
            params = list(target.get_arguments()) if target is not None else []
            for index, arg in enumerate(args):
                if (_cursor_contains(arg, literal)
                        and _direct_value_path(cidx, arg, literal)):
                    if index < len(params):
                        return params[index].type, f"argument {index + 1} type"
                    return None
            return None

        if node.kind == cidx.CursorKind.RETURN_STMT:
            children = list(node.get_children())
            if len(children) != 1 or not _direct_value_path(cidx, children[0], literal):
                return None
            function_kinds = {
                cidx.CursorKind.FUNCTION_DECL,
                cidx.CursorKind.CXX_METHOD,
                cidx.CursorKind.CONVERSION_FUNCTION,
                cidx.CursorKind.FUNCTION_TEMPLATE,
            }
            function = next((owner for owner in reversed(stack[:pos])
                             if owner.kind in function_kinds), None)
            if function is not None:
                return function.result_type, "function return type"
            return None

        if node.kind in (cidx.CursorKind.VAR_DECL,
                          cidx.CursorKind.PARM_DECL,
                          cidx.CursorKind.FIELD_DECL):
            children = [child for child in node.get_children()
                        if _cursor_contains(child, literal)]
            if any(_direct_value_path(cidx, child, literal) for child in children):
                return node.type, "declared initializer type"
            return None

        if node.kind == cidx.CursorKind.BINARY_OPERATOR and node.spelling == "=":
            children = list(node.get_children())
            if (len(children) == 2 and _cursor_contains(children[1], literal)
                    and _direct_value_path(cidx, children[1], literal)):
                return children[0].type, "assignment target type"
            return None
    return None


def _classify(cidx, literal, stack, value, enum_values, null_available):
    if _explicit_cast_ancestor(cidx, stack):
        return "numeric", "", "", "explicit conversion is an ingest boundary"

    parent = stack[-1] if stack else None
    if parent is not None and parent.kind == cidx.CursorKind.UNEXPOSED_EXPR:
        typed = _typed_value_classification(
            cidx, value, parent.type, null_available, "implicit conversion")
        if typed is not None:
            return typed

    bool_type = _binary_bool_context(cidx, literal, stack)
    if value in (0, 1) and bool_type:
        return ("boolean", "true" if value else "false", bool_type,
                "equality with a bool operand")

    enum_context = _binary_enum_context(cidx, literal, stack, enum_values)
    if enum_context is not None and value is not None:
        enum_type, values = enum_context
        names = values.get(value, set())
        if len(names) == 1:
            name = next(iter(names))
            return ("enum", name, enum_type,
                    f"equality with {enum_type}; value has one enumerator")
        if len(names) > 1:
            return ("numeric", "", enum_type,
                    f"{enum_type} value has aliases: {', '.join(sorted(names))}")

    expected = _expected_semantic_context(cidx, literal, stack)
    if expected is not None:
        ty, reason = expected
        typed = _typed_value_classification(
            cidx, value, ty, null_available, reason)
        if typed is not None:
            return typed

    return "numeric", "", "", "no uniquely typed semantic replacement"


def _cursor_contains(outer, inner) -> bool:
    outer_file = outer.location.file
    inner_file = inner.location.file
    if outer_file is None or inner_file is None or outer_file.name != inner_file.name:
        return False
    return outer.extent.start.offset <= inner.location.offset < outer.extent.end.offset


def _call_argument_context(cidx, literal, stack):
    for node in reversed(stack):
        if node.kind != cidx.CursorKind.CALL_EXPR:
            continue
        args = list(node.get_arguments())
        for index, arg in enumerate(args):
            if not _cursor_contains(arg, literal):
                continue
            target = node.referenced
            name = ""
            if target is not None:
                name = target.displayname or target.spelling
            if not name:
                name = node.displayname or node.spelling or "<indirect-call>"
            return f"{name} argument {index + 1}"
    return None


def _nearest_expression_context(cidx, stack):
    bitwise = {"&", "|", "^", "<<", ">>"}
    comparison = {"==", "!=", "<", "<=", ">", ">="}
    arithmetic = {"+", "-", "*", "/", "%"}
    for node in reversed(stack):
        if node.kind == cidx.CursorKind.ARRAY_SUBSCRIPT_EXPR:
            return "array-index", "array subscript"
        if node.kind != cidx.CursorKind.BINARY_OPERATOR:
            continue
        if node.spelling in bitwise:
            return "bitwise-or-packing", f"operator {node.spelling}"
        if node.spelling in comparison:
            return "comparison-or-bound", f"operator {node.spelling}"
        if node.spelling in arithmetic:
            return "arithmetic", f"operator {node.spelling}"
    return None


def _review_group(cidx, literal, stack, scope, value, classification):
    if classification in {"null-pointer", "boolean", "enum"}:
        return "existing-symbol", classification
    if scope == "named-enum-definition":
        return "named-definition", "enumerator value"
    if scope in {"data-initializer-or-extent", "field-or-class-extent"}:
        return "data-or-extent", scope
    if any(node.kind == cidx.CursorKind.INIT_LIST_EXPR for node in stack):
        return "initializer-payload", "initializer list"

    call = _call_argument_context(cidx, literal, stack)
    if call is not None:
        return "call-argument", call
    if scope == "function-body" and value in (-1, 0, 1):
        return "trivial-function-literal", str(value)
    expression = _nearest_expression_context(cidx, stack)
    if expression is not None:
        return expression
    return "unresolved", "no narrower AST context"


_IDENTIFIER_AT = re.compile(rb"[A-Za-z_]\w*")


def _type_class(cidx, ty) -> str:
    """enum | bool | pointer | integer | char | float | other."""
    canonical = ty.get_canonical()
    kind = canonical.kind
    T = cidx.TypeKind
    if kind == T.ENUM:
        return "enum"
    if _semantic_type_role(cidx, ty) == "boolean":
        return "bool"
    if kind in (T.POINTER, T.MEMBERPOINTER):
        return "pointer"
    if kind in (T.CHAR_U, T.UCHAR, T.CHAR_S, T.SCHAR, T.WCHAR):
        return "char"
    if kind in (T.USHORT, T.UINT, T.ULONG, T.ULONGLONG, T.SHORT, T.INT, T.LONG,
                T.LONGLONG):
        return "integer"
    if kind in (T.FLOAT, T.DOUBLE, T.LONGDOUBLE):
        return "float"
    return "other"


def _destination_type(cidx, key: str, declaration):
    """The declared type a destination key stands for, or None."""
    if declaration is None:
        return None
    K = cidx.CursorKind
    head = key.split(":", 1)[0]
    if head == "call":
        marker = key.rfind(":argument:")
        try:
            index = int(key[marker + len(":argument:"):].split("/", 1)[0]) - 1
        except ValueError:
            return None
        parameters = list(declaration.get_arguments())
        return parameters[index].type if 0 <= index < len(parameters) else None
    if head == "index":
        return None
    if declaration.kind in (K.FUNCTION_DECL, K.CXX_METHOD, K.FUNCTION_TEMPLATE,
                            K.CONVERSION_FUNCTION):
        return declaration.result_type
    return declaration.type


def _site_traits(cidx, literal, stack, declaration, scope) -> list[str]:
    """Machine facts the review list pre-classifies trivial groups from."""
    K = cidx.CursorKind
    traits = []
    transparent = {K.PAREN_EXPR, K.UNEXPOSED_EXPR, K.UNARY_OPERATOR}
    functions = {K.FUNCTION_DECL, K.CXX_METHOD, K.CONSTRUCTOR, K.DESTRUCTOR,
                 K.CONVERSION_FUNCTION, K.FUNCTION_TEMPLATE}
    # the nearest operator the literal is a direct operand of
    for pos in range(len(stack) - 1, -1, -1):
        node = stack[pos]
        if node.kind in transparent:
            continue
        below = stack[pos + 1] if pos + 1 < len(stack) else literal
        if node.kind in (K.BINARY_OPERATOR, K.COMPOUND_ASSIGNMENT_OPERATOR):
            op = node.spelling
            children = list(node.get_children())
            other = None
            if len(children) == 2:
                other = children[1] if _same_cursor(children[0], below) else children[0]
            if op in ("==", "!="):
                traits.append("eq")
            elif op == "=":
                traits.append("init")
            elif op in ("+", "-", "+=", "-=") and other is not None \
                    and _type_class(cidx, other.type) == "pointer":
                traits.append("ptr")
            if op in ("*", "/", "+", "-", "%") and other is not None and any(
                    child.kind == K.CXX_UNARY_EXPR
                    for child in other.walk_preorder()):
                traits.append("sizeof")
        elif node.kind in (K.VAR_DECL, K.FIELD_DECL):
            traits.append("init")
            if node.kind == K.VAR_DECL and scope != "function-body" \
                    and node.type.is_const_qualified() \
                    and _type_class(cidx, node.type) in ("integer", "char", "enum", "bool"):
                traits.append("named-def")
        elif node.kind == K.CXX_UNARY_EXPR:
            traits.append("sizeof")
        break
    # the init or the step clause of a for statement, never its condition
    for pos in range(len(stack) - 1, -1, -1):
        node = stack[pos]
        if node.kind in functions or node.kind in (
                K.COMPOUND_STMT, K.IF_STMT, K.WHILE_STMT, K.DO_STMT, K.SWITCH_STMT):
            break
        if node.kind == K.FOR_STMT:
            clause = stack[pos + 1] if pos + 1 < len(stack) else literal
            body = list(node.get_children())[-1]
            if not _same_cursor(body, clause) and (
                    clause.kind in (K.DECL_STMT, K.COMPOUND_ASSIGNMENT_OPERATOR)
                    or (clause.kind == K.BINARY_OPERATOR
                        and clause.spelling in ("=", ","))):
                traits.append("loop")
            break
    if declaration is not None and declaration.kind in (K.VAR_DECL, K.PARM_DECL):
        owner = declaration.semantic_parent
        if owner is not None and owner.kind in functions:
            traits.append("local")
    return traits


def _scan_entry_full(payload):
    """(sites, named uses, enum tables, error) of one translation unit.

    `named uses` maps a destination key to {name: value} for every enumerator
    and every macro-spelled constant that reaches it; `enum tables` maps an
    enum type's spelling to {value: [names]} for each enum-typed destination.
    """
    entry, repo_text = payload
    repo = Path(repo_text)
    import ctypes

    import clang.cindex as cidx
    K = cidx.CursorKind

    path = _source_path(entry, repo)
    args = _flags(entry)
    try:
        _require_cl_mode(args)
    except RuntimeError as exc:
        return [], {}, {}, f"{path}: {exc}"
    try:
        tu = cidx.Index.create().parse(
            str(path), args=args,
            options=cidx.TranslationUnit.PARSE_DETAILED_PROCESSING_RECORD)
    except cidx.TranslationUnitLoadError as exc:
        return [], {}, {}, f"{path}: libclang could not load TU: {exc}"
    errors = [d for d in tu.diagnostics if d.severity >= cidx.Diagnostic.Error]
    if errors:
        return [], {}, {}, f"{path}: parse error: {errors[0]}"

    lib = cidx.conf.lib
    lib.clang_getSpellingLocation.argtypes = lib.clang_getInstantiationLocation.argtypes
    enum_values: dict = {}
    top_level = list(tu.cursor.get_children())
    null_available = any(
        node.kind == K.MACRO_DEFINITION and node.spelling == "NULL"
        for node in top_level)
    cache: dict[Path, bytes] = {}
    sites: list[Site] = []
    named: dict[str, dict[str, int]] = {}
    enums: dict[str, dict[int, list[str]]] = {}
    project: dict[str, tuple] = {}

    def locate(name: str):
        """(resolved path, repo-relative path) of a project file, else None."""
        if name not in project:
            source = Path(name).resolve()
            try:
                rel = source.relative_to(repo)
            except ValueError:
                rel = None
            project[name] = (source, rel) if rel is not None \
                and rel.parts[0] in ("src", "include") else None
        return project[name]

    def written(node):
        """Where the literal's own token is written, when that is a project
        file: a macro argument is written at the call, not at the macro."""
        handle, line, column, offset = (cidx.c_object_p(), ctypes.c_uint(),
                                        ctypes.c_uint(), ctypes.c_uint())
        lib.clang_getSpellingLocation(node.location, ctypes.byref(handle),
                                      ctypes.byref(line), ctypes.byref(column),
                                      ctypes.byref(offset))
        if not handle:
            return None
        found = locate(cidx.File(handle).name)
        if found is None:
            return None
        return found[0], found[1], line.value, column.value, offset.value

    def name_use(node, stack, name, value):
        key, _label, _declaration = semantic_destination(cidx, node, stack)
        if key and value is not None:
            named.setdefault(key, {}).setdefault(name, value)

    def literal(node, stack):
        found = locate(node.location.file.name)
        position = None
        if found is not None:
            source, rel = found
            raw = _raw_number(source, node.location.offset, cache)
            if raw is not None:
                position = (source, rel, node.location.line, node.location.column,
                            node.location.offset)
        macro_argument = False
        if position is None:
            # An argument is written after the macro's name, in the same
            # file. A literal of a macro BODY is the macro's own text: it
            # stays a lexical row and the use counts as a named one.
            spelled = written(node)
            if spelled is not None and not (
                    found is not None and spelled[0] == found[0]
                    and spelled[4] > node.location.offset):
                spelled = None
            raw = _raw_number(spelled[0], spelled[4], cache) if spelled else None
            if raw is None:
                # a constant some macro names: TRUE, MAX_PATH, a project macro
                if found is not None:
                    text = cache[found[0]]
                    match = _IDENTIFIER_AT.match(text, node.location.offset)
                    # `NAME(...)` computes; only an object-like macro names
                    if match and text[match.end():].lstrip()[:1] != b"(":
                        from gruntz.verify.enum_reuse import _evaluate_integer
                        name_use(node, stack, match.group().decode("ascii"),
                                 _evaluate_integer(cidx, node))
                return
            position, macro_argument = spelled, True
        source, rel, line, column, offset = position
        spelling, value = raw
        site_null_available = null_available
        if source.suffix.lower() in (".h", ".hpp", ".inl"):
            site_null_available = bool(re.search(rb"\bNULL\b", cache[source]))
        if stack and stack[-1].kind == K.UNARY_OPERATOR:
            unary = "".join(tok.spelling for tok in stack[-1].get_tokens())
            if unary.startswith("-") and value is not None:
                value = -value
                spelling = "-" + spelling
        scope, function = _scope(cidx, stack)
        cls, repl, context, reason = _classify(
            cidx, node, stack, value, enum_values, site_null_available)
        review_group, review_context = _review_group(
            cidx, node, stack, scope, value, cls)
        key, label, declaration = semantic_destination(cidx, node, stack)
        traits = _site_traits(cidx, node, stack, declaration, scope)
        if macro_argument:
            traits.append("macro-argument")
        dest_type = ""
        ty = _destination_type(cidx, key, declaration) if key else None
        if ty is not None:
            dest_type = _type_spelling(ty)
            kind = _type_class(cidx, ty)
            traits.append("type:" + kind)
            if kind == "enum" and dest_type not in enums:
                enums[dest_type] = {
                    number: sorted(names) for number, names in
                    _enum_table(cidx, ty, enum_values).items()}
        sites.append(Site(
            str(rel), line, column, offset, function, scope, spelling, value,
            cls, repl, context, review_group, review_context, reason,
            key, label, "ast", ",".join(sorted(set(traits))), dest_type))

    def walk(node, stack=()):
        kind = node.kind
        if kind == K.INTEGER_LITERAL and node.location.file:
            literal(node, stack)
        elif kind == K.DECL_REF_EXPR and node.referenced is not None \
                and node.referenced.kind == K.ENUM_CONSTANT_DECL:
            name_use(node, stack, node.referenced.spelling,
                     node.referenced.enum_value)
        for child in node.get_children():
            walk(child, stack + (node,))

    # Only declarations written in the project can hold a project literal;
    # the SDK and vendor headers are parsed, never walked.
    root = (tu.cursor,)
    for top in top_level:
        if top.location.file is not None and locate(top.location.file.name):
            walk(top, root)
    return sites, named, enums, None


def _scan_entry(payload):
    sites, _named, _enums, error = _scan_entry_full(payload)
    return sites, error


def _merge_sites(results):
    rows: dict[tuple[str, int], Site] = {}
    errors: list[str] = []
    for sites, error in results:
        if error:
            errors.append(error)
            continue
        for site in sites:
            key = (site.file, site.offset)
            old = rows.get(key)
            unavailable = "NULL is not visible" in site.reason
            old_unavailable = old is not None and "NULL is not visible" in old.reason
            if old is None or unavailable or (site.proven and not old.proven
                                               and not old_unavailable):
                rows[key] = site
    return rows, errors


def scan_entries(entries: list[dict], *, repo: Path = REPO, jobs: int = 1):
    before = source_stamp(repo)
    payloads = [(entry, str(repo.resolve())) for entry in entries]
    if jobs <= 1:
        results = map(_scan_entry, payloads)
    else:
        pool = ProcessPoolExecutor(max_workers=jobs)
        results = pool.map(_scan_entry, payloads)
    try:
        rows, errors = _merge_sites(results)
    finally:
        if jobs > 1:
            pool.shutdown()
    if source_stamp(repo) != before:
        errors.append("project source changed during the constant census; rerun on a stable tree")
    return sorted(rows.values(), key=lambda x: (x.file, x.offset)), errors


def scan_named(entries: list[dict], *, repo: Path = REPO, jobs: int = 1):
    """`scan_entries` plus the named constants and enum tables of every
    destination: (sites, named uses, enum tables, errors)."""
    before = source_stamp(repo)
    if repo == REPO:
        from gruntz.verify import tu_store
        results = tu_store.scan(
            "constants", _scan_entry_full,
            [tu_store.Job(tu_store.source_of(entry), _flags(entry),
                          (entry, str(repo.resolve()))) for entry in entries],
            processes=jobs, failed=lambda r: r[3],
            modules=("verify/constants.py", "verify/constant_context.py",
                     "verify/enum_reuse.py", "verify/srcscan.py"))
    else:
        from gruntz.verify import census
        results = census.run_pool(
            _scan_entry_full, [(entry, str(repo.resolve())) for entry in entries], jobs)
    rows, errors = _merge_sites((sites, error) for sites, _n, _e, error in results)
    named: dict[str, dict[str, int]] = {}
    enums: dict[str, dict[int, list[str]]] = {}
    for _sites, unit_named, unit_enums, error in results:
        if error:
            continue
        for key, names in unit_named.items():
            named.setdefault(key, {}).update(names)
        for name, table in unit_enums.items():
            enums.setdefault(name, table)
    if source_stamp(repo) != before:
        errors.append("project source changed during the constant census; rerun on a stable tree")
    return sorted(rows.values(), key=lambda x: (x.file, x.offset)), named, enums, errors


def source_stamp(repo: Path):
    """Reject reports assembled from changing files during parallel work."""
    return {str(path): (path.stat().st_mtime_ns, path.stat().st_size)
            for root in (repo / "src", repo / "include")
            for path in root.rglob("*")
            if path.is_file() and path.suffix in _SOURCE_EXTENSIONS}


def project_entries(*, cdb: Path = CDB, repo: Path = REPO):
    """Every project C++ translation unit's database entry, or raise."""
    from gruntz.verify import census
    entries, notes, fatal = census.project_entries(cdb, repo=repo)
    if fatal:
        raise (FileNotFoundError if "no compile database" in fatal
               else RuntimeError)(fatal)
    for note in notes:
        print(f"[constants] note: {note}", file=sys.stderr)
    return entries


def scan(*, cdb: Path = CDB, repo: Path = REPO, jobs: int = 1):
    entries = project_entries(cdb=cdb, repo=repo)
    sites, errors = scan_entries(entries, repo=repo, jobs=jobs)
    return complete_source_coverage(sites, repo=repo), errors


# Preprocessing-number tokens must be consumed whole before asking whether
# they are integer literals (otherwise 1.5, 2e10 or identifier2 become hits).
_LEX_TOKEN = re.compile(r"[A-Za-z_]\w*|(?:\d|\.\d)(?:[eEpP][+-]|[\w.])*")
_ANNOTATION = re.compile(r"\b(?:RVA(?:_\w+)?|DATA(?:_\w+)?)\s*\([^)]*$")


def complete_source_coverage(sites: list[Site], *, repo: Path = REPO) -> list[Site]:
    """Backstop the AST with every source integer token, even inactive macros.

    Lexical-only rows explicitly lack semantic evidence.  They cannot become
    automatic fixes or disappear from the review total because Clang skipped
    a conditional branch, unused macro, or unreferenced header.
    """
    rows = {(s.file, s.offset): s for s in sites}
    cache = {}
    for root in (repo / "src", repo / "include"):
        for path in sorted(root.rglob("*")):
            if not path.is_file() or path.suffix not in _SOURCE_EXTENSIONS:
                continue
            raw = path.read_bytes()
            # latin1 gives a one-to-one map from characters to byte offsets.
            code = blank_comments(raw.decode("latin1"))
            code = _STRING.sub(_blank_literal, code)
            code = _CHAR.sub(_blank_literal, code)
            rel = str(path.relative_to(repo))
            for token in _LEX_TOKEN.finditer(code):
                offset = token.start()
                if (rel, offset) in rows or not _NUMBER.fullmatch(token.group().encode()):
                    continue
                number = _raw_number(path, offset, cache)
                if number is None:
                    continue
                spelling, value = number
                start = code.rfind("\n", 0, offset) + 1
                prefix = code[start:offset]
                if _ANNOTATION.search(prefix):
                    group, reason = "source-label", "retail address/size annotation"
                elif prefix.lstrip().startswith("#"):
                    group, reason = "preprocessor", "macro or conditional; no expression AST"
                elif path.suffix == ".rc":
                    group, reason = "resource-script", "resource compiler input; no C++ expression AST"
                else:
                    group, reason = "unparsed-source", "no literal AST at source token; requires review"
                rows[rel, offset] = Site(
                    rel, code.count("\n", 0, offset) + 1, offset - start + 1,
                    offset, "", "lexical-only", spelling, value, "numeric", "", "",
                    group, reason, reason, "", "", "lexical")
    return sorted(rows.values(), key=lambda s: (s.file, s.offset))


def write_groups(path: Path, sites: list[Site]) -> None:
    """Derived destination worklist; an absent identity is never a shared key."""
    import csv
    groups = {}
    for site in sites:
        key = site.context_key or f"source:{site.file}:{site.offset}"
        groups.setdefault(key, []).append(site)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="") as output:
        writer = csv.writer(output, delimiter="\t")
        writer.writerow(["context_key", "context_label", "sites", "values", "sample_locations",
                         "review_groups", "disposition"])
        for key, rows in sorted(groups.items(), key=lambda pair: (-len(pair[1]), pair[0])):
            automatic = all(s.proven for s in rows)
            defined = all(s.review_group in {"named-definition", "source-label"} for s in rows)
            writer.writerow([key, rows[0].context_label, len(rows),
                             ",".join(map(str, sorted({s.value for s in rows if s.value is not None}))),
                             ";".join(f"{s.file}:{s.line}:{s.column}" for s in rows[:20]),
                             ",".join(sorted({s.review_group for s in rows})),
                             "needs-existing-name" if automatic else
                             "definition-or-label" if defined else "pending-review"])


def write_report(path: Path, sites: list[Site]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    columns = [field.name for field in fields(Site)]
    lines = ["\t".join(columns)]
    for site in sites:
        row = asdict(site)
        lines.append("\t".join("" if row[name] is None else str(row[name])
                               for name in columns))
    path.write_text("\n".join(lines) + "\n")


def findings(sites: list[Site]) -> list[str]:
    return [f"{site.file}:{site.line}:{site.column}: {site.spelling} -> "
            f"{site.replacement} ({site.reason})"
            for site in sites if site.proven]


def apply_proven(sites: list[Site], *, repo: Path = REPO) -> int:
    by_file: dict[str, list[Site]] = {}
    for site in sites:
        if site.proven:
            by_file.setdefault(site.file, []).append(site)
    applied = 0
    for rel, file_sites in sorted(by_file.items()):
        path = repo / rel
        raw = path.read_bytes()
        for site in sorted(file_sites, key=lambda item: item.offset, reverse=True):
            old = site.spelling.encode("ascii")
            replacement = site.replacement.encode("ascii")
            if raw[site.offset:site.offset + len(old)] != old:
                raise RuntimeError(
                    f"{rel}:{site.line}:{site.column}: source changed since scan")
            raw = raw[:site.offset] + replacement + raw[site.offset + len(old):]
            applied += 1
        path.write_bytes(raw)
    return applied


def legacy_boolean_spellings(*, repo: Path = REPO) -> list[str]:
    findings = []
    for root_name in ("include", "src"):
        root = repo / root_name
        if not root.is_dir():
            continue
        for path in sorted(root.rglob("*")):
            if not path.is_file() or path.suffix not in _SOURCE_EXTENSIONS:
                continue
            code = blank_comments(path.read_text(errors="ignore"))
            code = _STRING.sub(_blank_literal, code)
            code = _CHAR.sub(_blank_literal, code)
            for match in _LEGACY_BOOLEAN.finditer(code):
                line = code.count("\n", 0, match.start()) + 1
                column = match.start() - code.rfind("\n", 0, match.start())
                rel = path.relative_to(repo)
                findings.append(
                    f"{rel}:{line}:{column}: {match.group()} -> "
                    f"{'true' if match.group() == 'TRUE' else 'false'}")
    return findings


def summary(sites: list[Site]) -> str:
    scopes = Counter(site.scope for site in sites)
    classes = Counter(site.classification for site in sites)
    values = Counter(site.value for site in sites
                     if site.scope == "function-body")
    nontrivial = [site for site in sites
                  if site.scope == "function-body" and site.value not in (-1, 0, 1)]
    nontrivial_groups = Counter(site.review_group for site in nontrivial)
    return (f"{len(sites)} bare numeric spelling(s): "
            f"{scopes['function-body']} function-body, "
            f"{scopes['data-initializer-or-extent']} data/extent, "
            f"{scopes['named-enum-definition']} named-enum, "
            f"{scopes['field-or-class-extent']} field/class; "
            f"function 0/1/-1={values[0]}/{values[1]}/{values[-1]}; "
            f"nontrivial review={len(nontrivial)} "
            f"(call {nontrivial_groups['call-argument']}, "
            f"bitwise {nontrivial_groups['bitwise-or-packing']}, "
            f"bound {nontrivial_groups['comparison-or-bound']}, "
            f"arithmetic {nontrivial_groups['arithmetic']}, "
            f"payload {nontrivial_groups['initializer-payload']}, "
            f"unresolved {nontrivial_groups['unresolved']}); "
            f"proven replacements={sum(site.proven for site in sites)} "
            f"(NULL {classes['null-pointer']}, bool {classes['boolean']}, "
            f"enum {classes['enum']})")


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(
        prog="gruntz verify constants", description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--gate", action="store_true",
                        help="fail while any compiler-proven replacement remains; "
                             "with --ledger, fail when the review list is out of "
                             "step with the tree")
    parser.add_argument("-v", "--verbose", action="store_true",
                        help="print every compiler-proven replacement")
    parser.add_argument("--fix", action="store_true",
                        help="apply every compiler-proven replacement")
    parser.add_argument("--no-report", action="store_true",
                        help="do not write build/gen/bare_constants.tsv")
    parser.add_argument("--jobs", type=int,
                        default=min(12, multiprocessing.cpu_count()),
                        help="parallel libclang workers (default: up to 4)")
    parser.add_argument("--ledger", action="store_true",
                        help="report the destination groups against "
                             "config/reviews/constants.tsv instead of the census")
    parser.add_argument("--extend-ledger", action="store_true",
                        help="rewrite config/reviews/constants.tsv: regenerate the "
                             "mechanical columns, add new groups, drop vanished "
                             "ones, reopen rows whose fingerprint changed")
    parser.add_argument("--todo", action="store_true",
                        help="print the pending rows of the review list (no scan)")
    parser.add_argument("--unit", type=unit_name, default="",
                        help="with --todo: only groups owned by this unit's source")
    parser.add_argument("--file", nargs="+", action="extend", default=[],
                        help="with --todo: only groups owned by these files "
                             "(paths or basenames)")
    parser.add_argument("--stats", action="store_true",
                        help="print verdict totals of the review list (no scan)")
    from gruntz.verify import ledger_renames
    ledger_renames.add_arguments(parser)
    args = parser.parse_args(argv)
    if args.ledger or args.extend_ledger or args.todo or args.stats:
        from gruntz.verify import constants_ledger
        if args.stats:
            return constants_ledger.print_stats()
        if args.todo:
            return constants_ledger.print_todo(unit=args.unit,
                                               files=tuple(args.file))
        return constants_ledger.run(args, jobs=max(1, args.jobs),
                                    extend=args.extend_ledger, gate=args.gate,
                                    sites_report=not args.no_report)

    def discard_stale_reports():
        if not args.no_report:
            REPORT.unlink(missing_ok=True)
            REPORT.with_name("constant_contexts.tsv").unlink(missing_ok=True)

    try:
        sites, errors = scan(jobs=max(1, args.jobs))
    except (FileNotFoundError, RuntimeError) as exc:
        discard_stale_reports()
        print(f"[constants] FATAL: {exc}")
        return 2
    if errors:
        discard_stale_reports()
        for error in errors[:20]:
            print(f"   {error}")
        if len(errors) > 20:
            print(f"   ... and {len(errors) - 20} more")
        print(f"[constants] FATAL: {len(errors)} translation unit(s) did not parse")
        return 2
    if args.fix:
        try:
            applied = apply_proven(sites, repo=REPO)
        except (OSError, RuntimeError) as exc:
            print(f"[constants] FATAL: {exc}")
            return 2
        print(f"[constants] applied {applied} compiler-proven replacement(s)")
        return 0
    if not args.no_report:
        write_report(REPORT, sites)
        write_groups(REPORT.with_name("constant_contexts.tsv"), sites)
    bad = findings(sites)
    legacy_booleans = legacy_boolean_spellings(repo=REPO)
    if args.verbose:
        for finding in bad + legacy_booleans:
            print(f"   {finding}")
    print(f"[constants] {summary(sites)}")
    print(f"[constants] legacy TRUE/FALSE spelling(s): {len(legacy_booleans)}")
    if not args.no_report:
        print(f"[constants] report: {REPORT.relative_to(REPO)}")
    if args.gate and (bad or legacy_booleans):
        print(f"[constants] FAIL: {len(bad)} compiler-proven replacement(s), "
              f"{len(legacy_booleans)} legacy boolean spelling(s) remain")
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
