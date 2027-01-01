# Reviewing integer constants

Run inside `nix develop`, with `GRUNTZ_DIR` set to the current worktree. After
adding a vendor include directory, regenerate the analysis compilation database
with `python3 -m gruntz.graph.compdb` before running either census.

```
gruntz verify constants
gruntz verify enum-reuse
```

Both commands require every project C++ translation unit to parse. A failed
parse is an incomplete census, never evidence that the affected files have no
findings. Reports are derived files under `build/gen/`; regenerate them after
source changes.

The review itself is recorded in two committed lists:
`config/reviews/constants.tsv` for bare numbers (below) and
`config/reviews/enum-reuse.tsv` for named constants. The other cleanup lists
and the contract they share are in [the cleanup README](README.md).

## The bare-number review list

```
gruntz verify constants --ledger                  # report against the list
gruntz verify constants --ledger --extend-ledger  # rewrite the list
gruntz verify constants --ledger --gate           # exit 1 when out of step
gruntz verify constants --todo --file Grunt.cpp   # pending rows of one file
gruntz verify constants --stats
```

`config/reviews/constants.tsv` has one row per destination group: every
literal that reaches one callee parameter, field, variable, comparison
operand, switch discriminator, array extent or function return, whatever its
value. Groups that hold only `0`, `1` or `-1` have rows like every other.

| column | meaning |
| :-- | :-- |
| `key` | the census's declaration identity. The byte offset that the identity of a local or of a file static carries is removed, so an edit above it keeps the row. A rename (of the local too) or a changed signature gives the row another key and [keeps its review](README.md#renames-keep-the-review) |
| `kind` | `call`, `value` (assignment, initializer, `==`, `!=`, `case`), `operand(<)` and the other ordered or mask operators, `index`, `extent`, `return`, `initializer`; `nodest` for literals with no identified destination, grouped by function and expression role; `unparsed`, `preprocessor` and `resource` for literals no AST reaches, grouped by file |
| `destination`, `type` | the readable destination and its declared type |
| `values`, `sites`, `files` | distinct values (the first twelve), literal sites, files that hold them |
| `owner` | the file with the most sites: the lane the row belongs to |
| `candidates` | names that already exist for these values: every enumerator or macro-spelled constant that reaches the same destination with one of them, and the members of an enum-typed destination |
| `named_here` | distinct names that reach the destination with any value |

`--ledger` also writes `build/gen/reviews/constant_sites.tsv`: every literal
site with the key of its row. Address labels (`RVA`, `DATA`) and enumerator
definitions are not rows; the second belong to `enum-reuse.tsv`.

The tool gives a provably trivial group a machine verdict:

| verdict | the whole group is |
| :-- | :-- |
| `auto:proven-replacement` | sites `constants --fix` rewrites to `NULL`, `true`/`false` or an enumerator |
| `auto:named-definition` | the initializer of a `const` integral at file or class scope |
| `auto:loop-counter` | `0`, `1` or `-1` in the init or step clause of a `for` |
| `auto:local-zero-init` | a plain integer local that only ever receives `0` |
| `auto:index-zero` | subscript `0` |
| `auto:pointer-arithmetic` | `0`, `1` or `-1` added to or taken from a pointer |
| `auto:sizeof-arithmetic` | an operand of an expression over `sizeof` |
| `auto:sign-test` | `<`, `>`, `<=` or `>=` between a plain number and `0` |
| `auto:zero-count-compare` | `== 0` or `!= 0` on a plain integer whose name says count, size or length |
| `auto:resource-script` | resource compiler input |

One site outside the shape leaves the group `pending`. A reviewer then writes:

| verdict | meaning |
| :-- | :-- |
| `named` | the sites now use a project name; the note says which |
| `sdk:<NAME>` | the values are an SDK domain; name the macro or enum family |
| `enum:<Type>` | the destination is that enum's domain |
| `count/size` | a count, an extent or a byte size with no shared name |
| `arithmetic` | part of a computation, not a domain value |
| `keep` | reviewed and left as written; the note says why |

The fingerprint is the key, the full value set and the site count by power of
two (`1`, `2-3`, `4-7`, ...). A new value or a doubling of the sites reopens a
reviewed row; a moved site does not.

## Literal coverage and destinations

`bare_constants.tsv` records source position, enclosing function, expression
classification, value, semantic destination and coverage origin. AST rows carry
the compiler's expression context. A lexical backstop also records integers in
unused macros, inactive branches, unreferenced headers and resource scripts.
A literal written as a macro argument is an AST row at the place it is
written; a literal in a macro's own body stays a lexical row.
Resource-script rows are identified separately from C++ expressions. These rows explicitly
lack AST evidence. Retail address/size annotations are identified separately;
unparsed source is still review work.

`constant_contexts.tsv` groups sites by declaration identity: a callee parameter,
field or variable, comparison operand, switch discriminator, array index/extent,
or function return. Each group includes a total and up to twenty example
locations; the site report retains every location. Overloaded functions and
methods with the same spelling in different classes have different keys.
Macro-expanded arguments are distinguished by their AST ancestor paths; their
source extents can overlap even when they occupy different parameters.
Intermediate operations remain in the
key, so an operand used to construct a value is distinguishable from the value
itself. Sites without a proven destination keep separate source keys.

These are review leads, not equivalence proofs. The same `Read` length parameter
can receive sizes for unrelated records. Follow the destination buffer and its
declaration before substituting `sizeof`; a deliberate partial read must keep
its existing bound. Likewise, `0`, `1` and `-1` can be state codes, versions or
sentinels as well as arithmetic identities. Small values are not automatically
classified as safe to leave unnamed.

For each domain, inspect its complete producers and consumers. Use an existing
name when the identity agrees, introduce only evidence-backed names, and keep
obvious arithmetic/data literals. A pending row of the review list means this
review has not been completed. Plain `constants --gate` checks only the small
compiler-proven replacement set and legacy boolean spellings; passing it
cannot establish that every literal has been accounted for.

## Named constants and uniqueness

`enum_reuse.tsv` includes evaluated enum members, object-like constant macros and
const integral declarations. Clang evaluates expressions using the target ABI;
runtime const locals and non-integral declarations are not integer constants.
`named_constant_coverage.tsv` records the evaluation/exclusion evidence. An
unresolved declaration must remain visible rather than being assigned zero or
silently dropped.

If named-constant coverage is incomplete, numeric reports use `.partial.tsv`
suffixes and `enum_reuse_status.json` records the incomplete state. Old successful
reports are removed so they cannot be mistaken for results of the failed run.
The status file's `complete` flag describes census coverage; pending ledger
decisions still fail the separate review check.

`enum_value_collisions.tsv` groups equal values and shows shared named/literal
destinations. `enum_domain_pairs.tsv` ranks shared semantic uses before numeric
overlap alone. Neither report authorizes merging names: equality of integers
does not establish equality of concepts.

Record decisions in the existing `config/reviews/enum-reuse.tsv` ledger.
`enum-reuse --extend-ledger` appends newly discovered domains as pending; it
does not mark them reviewed. Retain distinct domains with a concrete explanation
of their different meanings, or map duplicate names to their canonical owner.
Verify any source/signature change with the normal build and merge gates before
banking it.

When a source alias is replaced by an object-size expression or a vendor name,
use the `replace` decision instead of retaining an unnecessary declaration.
Map each removed member as
`OLD=expression:src/Owner.cpp::sizeof(buffer)` (or the SDK identifier) in
`member_reuse`. Keep ordinary mappings for any surviving members of the same
domain; `current_enums` lists only their current domains. Preserve the original
member/value snapshot and explain the replacement's meaning and evidence in
`reason`.

The check requires the retired name to be absent from project code and the
replacement tokens to occur in the specified source file. These checks detect
stale decisions; they do not establish semantic equivalence or evaluate the
replacement. Review the complete use family, SDK declaration or object layout,
and verify the compiled result before accepting the decision. A named
compile-time value does not imply a stored retail datum or justify a `DATA` tag.
