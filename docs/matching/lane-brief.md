# Brief for one matching lane

You own the functions below 100 in the units the coordinator names. Other
workers own other units and may be editing them right now.

## Setup

- Work only in your worktree. Run everything inside `nix develop --command
  bash -c '...'`, commits too. `gruntz` works on the checkout you stand in.
- Do all the work yourself. Commit on your branch per function. No push, no
  `gruntz verify bank`.
- Read first: [AGENTS.md](../../AGENTS.md) (takes precedence; its "Workflow"
  and "Matching rules" are the procedure), then the skills `match`,
  `wall-identifier`, `holista`, `helper-placement` and `sibling-evidence` in
  `.agents/skills/`.
- Never run the game, never use a decompiler on any Gruntz build.

## Order of work

1. `gruntz match <unit>` lists each function below 100 with its current score,
   its best (MAX) and its all-time peak (HIST).
2. **Lost matches first**: a function whose HIST is above its MAX matched
   better under an earlier source. `docs/todos/syntactic-recovery.tsv` and
   `docs/todos/state-drops.tsv` say why most of them fell. Find the revision
   (`git log -S`, `git log -L :Function:file`), see what changed since, and
   take the better form back unless the newer one is right by evidence and
   only compiler state differs.
3. Then by score, highest first: a function at 99 is usually one decision
   away, and what it teaches often repairs a neighbour.
4. For each function: `gruntz walls priors <rva>`, `gruntz walls diagnose
   <rva> --asm`, `gruntz walls semdiff <rva>`, `gruntz walls diff <rva>` for
   the whole function. Classify the difference before editing: referents,
   calls and inlining, control flow, registers and scheduling.
5. Grep `docs/todos/cleanup-proposals/*.md` for the function's name: the
   cleanup lanes wrote down what they tried and what still differs.

## What is known about this compiler

- **Inlining is budgeted per calling function.** cl 5.0 expands inline calls
  until the caller's cost budget is used up, then calls the out-of-line copy.
  Where retail calls and ours expands, our function lacks cost in front of
  that site: an inline member still written as plain field access, a missing
  constructor, a macro that was a call. Where retail expands and ours calls,
  ours has too much. `gruntz walls inline-trace` and `inline-solve` model it,
  and take `--try`.
- **The cost is the number of operators in the text**: a name, load, constant,
  member, operation, argument, `;` and each brace 1. So a pair of braces around one
  statement is 2; `x == false` 2 more than `!x`; `(a & b) != 0` 2 more than `(a & b)`;
  a local that is assigned 5 to 6; `m_x = 0` in a method 7. The spelling of an
  inline body is evidence, and the formatter inserts no braces. `gruntz walls
  inline-budget` prints the cost by line, and by how much a call misses (Tools).
- The engine libraries (`Wap`, `Wwd`) are compiled with `/Ob2`: small members
  that are not marked inline are expanded and their bodies still kept. A body
  nobody calls in retail is such a member. Settings per project:
  [project-settings.md](../vc5/project-settings.md).
- A shared inline's out-of-line copy is kept from the first object on the link
  line that emits it: [comdat-order.md](../vc5/comdat-order.md). `gruntz exact
  marks --source` lists what retail keeps elsewhere.
- Name hashes decide the order of locals on the frame and of uninitialised
  globals: [patterns](../vc5/patterns/) and
  [data-layout.md](../vc5/data-layout.md).
- **The score hides structure.** `gruntz match` and `gruntz walls diff` say below
  the score how far a function is apart with registers and stack slots masked:
  instructions, jumps that lead elsewhere, and the order of calls and exits.
  Compare candidates by these first; a nesting that scored 52 was nearer than one
  at 89.
- **Register order shows the inlines.** A value passed to an inline setter or
  getter takes EAX and does not advance the scratch-register rotation; a value
  stored or read directly takes the next register in turn. Rotated registers in
  a run of stores show where setters were.
- **A test the compiler removes still ends a block.** A getter or guard with a
  NULL test that leaves no instruction explains retail code that recomputes an
  index or moves a constant into another register behind it.
- **Named locals against expressions.** Where two values have swapped
  registers, replace a named local by its expression at each use, or the
  reverse. Values the compiler shares or hoists itself lie in memory; named
  locals stay in registers or on the FP stack, so retail's spills show which
  locals never existed.
- **Points.** A point built by its constructor adds call sites and gives `add
  -32` where a subtraction gave `sub 32`. A helper that returns a named point
  compiles differently from `return CPoint(x, y)`.
- **Parentheses in float expressions are kept as nodes.** They fix operand
  order and stop `a + b*C` from becoming `a - b*(-C)`. An extra `fxch`, or a
  negated constant that is not in retail's pool, is the sign. The scheduler
  counts them too, so they move loads and cut a long block elsewhere. A cast to
  a float type has the node in C style, `(float)(a / b)`, and loses it as
  `static_cast<float>(a / b)`; a cast to an integer never has it.
- **An inline wrapper has its own budget**: the caller's, divided by the sites
  that remain. A missing wrapper or forwarder looks like a wrong cost of the
  inner body.
- **Inlines the file cannot see.** A helper in a header the file does not
  include compiles as an outside call and never shows in `inline-trace`. Helper
  calls the original did not have are surplus sites.
- **`#include <new>`** declares `operator delete` as not throwing and removes an
  exception-state store in front of a `delete`.
- **Hand-fitted code hides calls.** Open-coded minimum and maximum against the
  map edges, coordinates kept in separate integers, a tile computed by shifts:
  written as the rectangle, point or accessor they are, retail's calls appear.
- **The count of names in front** decides operand order in commutative
  operations. Before a register or store-order residue is called bounded, or a
  header edit is said to have mended one, ask `gruntz names-in-front` (Tools). A
  function no count moves may lack a local or an accessor.
- **A tile passed by value** shows as half a point stored on the stack in
  front of a call. The routing code takes a tile as one `CPoint` (inline
  by-value overloads of `MoveToTile`, `IsValidTile`, `RouteUnitTo`); where the
  two halves lie in the places of used-up parameters they were two scalars.
  A caller that is exact with two pushed numbers refutes the point. Where our
  name fits its slot, so does `gruntz verify thunk-order --candidates`.
- **A value compared and then kept** was written twice, as the expression,
  not once into a local.
- **A score of 99.99 with no differing instruction** is a branch to another
  place, often a real fault in our control flow; `gruntz walls diff` shows it.
- **Two compiled versions.** A function `gruntz sibling find` marks `same-mix`
  differs between builds only by the count: a source that gives another
  build's version is right.
- **Two arms that end alike are written twice.** cl merges equal tails after
  it has chosen the registers, so each arm counts; written once, the order of
  everything in front changes. `break` to a shared `return` against a `return`
  in each arm decides whether arms of different cases merge.
- **A scratch register off by a request that nothing in retail makes** can be the
  copy of a tail: the first copy takes its requests and is then joined with the
  second. Write the tail at the `break` or shared `return` in front of the shift.
  `walls keys` and `walls priorities` cannot show it, neither adds a block.
- **A `return` in every arm of retail can be one `return` of the source.** cl
  copies a block of at most 20 bytes in place of a jump to it. Where a constant
  has a register that retail does not give it, try `break` to the one return in
  all arms together.
- **A value that survives calls with no call in its range** means a case
  without `break`: the fall-through keeps it alive.
- **Early returns against nesting** decide whether a constant gets a register.
- **A getter mixed with the member** ends the common use of the two reads; a
  getter in a test stops a store from being lifted out of both branches. In the
  first test of a function a getter loads its value (`mov eax,[esi+n]`,
  `cmp eax,k`), where the member is compared in memory.
- **`x = a; if (a == M) x = b;` is not `x = a == M ? b : a`.**
- **The pool tells literals from named constants:** literals lie in the order
  of their first use behind the named ones.
- **Register priorities can be computed** from `register-trace --blocks`: a block
  weighs as many as the different values it refers to (times 4 in a loop), an
  assignment or a use adds twice that to its value, a block the value only passes
  through takes it away once
  ([the rule](../tooling/tooling-map.md#register-priorities)). `gruntz walls
  priorities` measures which value is short by how much (Tools). Run it with
  `--limit 2200`: its default leaves out most of a long function.
- **A reference too few or too many** is often an argument: a limit given to an
  inline function as a variable and not as a constant, a value read again and
  not through a local, or the reverse.
- **A store that nothing reads** is the rest of a test with two branches that
  the compiler removed, such as a look-up with its bounds check.
- **Two scalars that are always set together** may be one object (`CSize`,
  `CPoint`): assigned whole, the second is loaded before the last use of the
  first. The same holds for a point handed over by value.
- **Locals in the reverse order of a call's arguments** were the arguments
  themselves, read through getters: cl evaluates from the last to the first.
- **The order of scratch-register requests gives the source's statement
  order**, even where the scheduler moved the stores.
- **Operand order** of `+ * | &` comes from a sort key (depth, leaves, a hash
  of the leaves). With a name in the key the count decides; with only
  temporaries in it no count helps, and an expression or local earlier in the
  function is missing or surplus. `--x[i]` and `++x[i]` take more temporaries
  than `x[i] -= 1` and `x[i] += 1` and give the same code. That no count helps
  is shown by `gruntz names-in-front UNIT`; `walls keys` stops at 1,023.
- **A release `TRACE` leaves no instruction but leaves signs:** a block
  boundary where none is visible (a value stored although the next statement
  could use the register), 12 of the inline budget, an unwind state without an
  action when its argument builds a `CString`, a count kept up to date that
  nothing reads, 4 temporaries and 1 more for each argument (`walls keys` says "temporaries only" and asks
  for tens of them; [what else takes some](../vc5/names-in-front.md#where-a-key-decides-code)). Where a residue is exactly one of these, a removed `TRACE` at
  that place is an accepted reading: apply it, say in one line of comment that
  its condition and words are ours, and give the row for
  `docs/todos/rule-exceptions.tsv`. Find the sign first; do not try places.
  A removed `TRACE` does not keep its arguments alive: a value that only it
  would read does not count as a reference.
- **Between two members is a member.** A function that stands between two
  methods of one class in retail's order was most likely written as that
  class's member, also when it never uses `this`. A caller that loads `ecx`
  in front of the call, a `ret N` without being a callback, or the member form
  of the name fitting its jump-table slot shows it; a one-use private helper is
  the exception.
- **A pair of numbers in a signature may be one `CPoint` or `SIZE` by value.** The
  call then copies a block, and the callee reads both halves from one object.
  `POINT` and `CPoint` are not the same here: which locals share a stack slot, and
  whether stores to it wait for other memory operations, follows from the type
  and from whether its address is taken. Test both, over all callers; where exact
  callers lose retail's code the two numbers were two numbers.
  A `CPoint` local also costs inline budget, because its empty constructor is
  expanded; a `POINT` local does not. One call too many or too few can be that word.
- **A getter that returns a point by value leaves stores that nothing reads** when
  a call follows in the same statement, and none when the statement ends before
  the next call. So a dead store that only retail has says: the point is built
  inside the argument of the call. One that only ours has, or an 8-byte temporary
  in another slot, says: the point has a statement of its own.
- **One getter, not two.** Where a helper fits some users and a variant of it the
  others, turn the order of its arms before keeping both: a `return` from each
  arm, the arm in use first, and a local with one `return` at the end count
  differently in every caller. A local of ours that only holds a getter's answer
  is a sign of the wrong form.
- **Guards nest.** `if (ok) { ...the rest... }` with one shared last `return`, and a
  later block as the `else` of an earlier guard, differ from early returns. Two
  such nestings can be needed together, each alone scoring worse. The demo shows
  which exits share a return.
- **A literal 0 and a literal 1 that both have a register only in ours** are one
  question, the shape of the returns. `OnStruck` needed three things at once: all of it
  under its first guard, the step in the arm that succeeds, one `return true` at the end.
- **The row is loaded before the column is multiplied** only where the row pointer is
  a local of its own and a block ends between it and the test. In one statement cl
  always multiplies first. An `if (...) TRACE(...)` ends a block, a bare `TRACE` does not.
- **A named `float` or `double` result can turn two independent instructions**: cl
  schedules once more before it gives out registers, but only when a floating
  local is still a variable in the back end. Look for `sched pre=1` in the dump
  of the trial; a name that the front end folds away changes nothing. A value
  that is stored into a `double` may have been a `float` local first.
- **One comparison that a hash orders can look like hundreds of wrong
  instructions**, because every register behind it changes. Run `gruntz walls keys
  --try` before rewriting such a function.
- **Arms of a `switch` stand in the order of the source**; Claw's version of the
  function usually has the same one.
- **A call that retail keeps and ours expands** can be the longer spelling of the
  same value, such as the free helper over the object's getter in place of the
  member.
- **A surviving header is taken whole.** Its unused names count too; a header that
  we carry only in part changes functions in every unit it reaches.
- **The score is printed rounded.** A function is exact when `gruntz match` no longer
  lists it below 100, not when it prints 100.00.
- **Exception tables are not scored.** A function at 100 can still have wrong
  ones (`gruntz walls eh`). They number the objects, temporaries and `new`s in
  the order of the source, so a state too few names a missing object below 100
  too. A state without an action is an object in code the compiler removed,
  such as a TRACE whose argument makes a CString.

## Tools

- `gruntz match <unit> --try FILE` scores another source for the unit without
  touching the tree; `--try include/X.h=FILE --units A,B` a header variant. A
  function keeps its row when the trial changes its signature: the `RVA()` label
  pairs it. `--try FOLDER` takes every file below its `include/` and `src/` that is
  not the tree's.
- `gruntz walls diff <rva> --try FILE --against-tree` shows which differing rows
  that trial fixes and adds, `--structure` only the rows that differ with
  registers and stack slots masked; `keys`, `diagnose`, `semdiff`, `eh`,
  `register-trace` and `stack-trace` take `--try` too. Never swap a trial into the
  tree to look at it.
- `--count N` on all of these and on `gruntz match` shows the function with N names
  more in front of the unit (0: the unit's own count, without the table's rows);
  `--json` of the two traces takes trials and counts.
- `gruntz walls keys <rva>` says for two operands in the wrong order whether the
  count of names can turn them (and which: `names`, `made`, or both), or only
  other temporaries in front of the place, and by how many numbers; and which
  differences no order of operands by a hash explains
  ([the order of operands](../tooling/tooling-map.md#the-order-of-operands)). Run
  it first when `walls diff` shows only registers, order or base and index.
- `gruntz walls priorities <rva>` when only registers differ: which value has which
  register in retail, whose priority is short by how much, and which block (by its
  lines) with one value or one reference more or less gives retail's choice. Look
  there in the source first.
- `gruntz walls inline-budget <rva>` when a call is expanded on one side only: the
  budget at the site, by how much it misses, how much more or less text in the
  caller or the callee turns it, and the callee's cost line by line. `--cost`
  prints the same of any function of the unit, so no bound needs working out by
  hand ([the budget](../tooling/inline-solver.md#the-budget-that-a-call-misses)).
- `gruntz build --moved` after a header edit lists what moved, split into
  units whose own source changed and units that only saw the header.
- `gruntz sibling find <rva>` and `gruntz sibling diff <rva> <build>
  --context 2`: the other Gruntz builds, Claw and Get Medieval, also where the
  class layout differs. A second compiled version of the same source decides
  between spellings retail cannot tell apart; look your functions up in
  `docs/todos/cleanup-proposals/sibling-shapes.md` first. `gruntz sibling ours
  <rva>` says whether your code already is another build's version.
- `gruntz walls eh <rva>` when a function has an exception frame: once at the
  start, where a difference in the states is a missing or surplus object, and
  again when it reaches 100, before you call it done: `gruntz build verify`
  fails on a difference there. `--try` works.
- `gruntz names-in-front UNIT` tries the whole range of counts on each function
  below 100 and writes nothing. If one is exact at some count, its source is
  right and counts as MAX 100: run `--write UNIT` and commit the changed rows of
  `config/exact/names-in-front.tsv` with your source. Do the same when `gruntz
  match` or `gruntz build` says that a function with a row is not exact. If the
  counts change a function and none makes it exact, one residue hangs on a name
  and another does not; work from its best count (`--try 'NAMES:MADE=FUNCTION'`).
  If none changes it, the line *pairs of operands that only a hash orders* says
  whether temporaries are left that can stand the wrong way round. Each told
  number is a forced decision: look for the source reason first
  ([names in front](../tooling/names-in-front.md)). Write a row only for a
  function of your own unit (`--write UNIT`); never run `--refresh`: one
  dedicated lane refreshes the whole table on main after landings. A function
  you edited that lost its row goes into your state-drops file with the cause
  "the count: for the refresh lane".
- `gruntz sema xref`, `gruntz sema disasm`, `gruntz sema class`: the retail
  image, assembly only.

## Rules

- No generated source variants, no declarations or locals added to steer codegen,
  no fake code. A lever is an A/B experiment that is removed again.
- A change must be explained by evidence: retail's bytes, a sibling build,
  surviving source, or a cost the compiler is known to charge.
- An unedited function in another unit that moves after your header edit is a
  state drop: record it, do not chase it. A current score below a held MAX
  with unchanged statements is for the names-in-front table, not for an edit.
- A function with a row in that table is right as far as its code can say: leave
  its source alone. For any other function below 100,
  [the findings](../todos/names-in-front-findings.md) say whether a count
  changes it.
- Keep a 100% match even when its source breaks a project rule; write the
  function, the rule and the deviation into your proposals file for
  `docs/todos/rule-exceptions.tsv`.
- Where retail itself does something its author cannot have meant, mark the
  statement with a `// Retail bug:` comment
  ([comment-markers.md](comment-markers.md)). Mark what you meet; do not go
  looking for it.
- When the evidence runs out, write down exactly what still differs (which
  instructions, which decision) in a short comment marker as
  [comment-markers.md](comment-markers.md) defines, mark a complete body whose
  residue is bounded `@early-stop`, and move on.
- Cross-unit changes (a member moved into a header, a renamed helper) are
  yours when your function needs them and the other users keep their code;
  measure with `gruntz build --moved` and say so in the report.

## A rename pass may be running

A tree-wide rename pass lands in checkpoints. When the coordinator says so, or
at your own clean commits, `git rebase main`: a conflict is main's new name in
a line you edited, so keep your statement with main's names, then `gruntz
build` and `gruntz match` your units again.

## What you commit

Your source edits, and in `config/reviews/pending/`:

- `<lane>.state-drops.tsv`, columns `rva unit function lost_max cur cause`,
  for functions whose best score fell.
- `<lane>.proposals.md` for what you found and could not do.

`README.md`, `config/reviews/*.tsv`, `docs/todos/*.tsv`,
`config/match_baseline.tsv` and `config/exact/link-marks.tsv` are written by
the landing.

## Finish

`gruntz build verify` once (a recorded drop is expected to show), `gruntz
link` with no unresolved external, a clean tree.

## Report

Per function: score before and after, what differed, the evidence for the
change, or what still differs and why the evidence ran out. Members or helpers
recovered and every other function each repaired. State drops. What in the
tools slowed you down.
