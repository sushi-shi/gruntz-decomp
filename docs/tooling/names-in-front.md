# The number of names in front

A few functions are retail's only for some counts of the names that are
declared in front of them ([the mechanism](../vc5/names-in-front.md)). The
original had some count. Most names of our headers are ours, so our count is
another one, and nothing in a source can say the right number. So it is told
to the compiler, by a table:

- **The source has every name that it should have.** A proven name, a typed
  enum, a header in its owner's place stays, also when a function falls for
  it. No declaration is added, removed or moved to get a count.
- **The count goes into the table**, `config/exact/names-in-front.tsv`.

A row says nothing about the original's headers, and it is no finding. It goes
away when the names in front are found.

## The command

```sh
gruntz build                             # first, so that the scores are those of the source
gruntz names-in-front --write            # the table made again
gruntz names-in-front                    # is each row right, and needed? rc 1 if not
gruntz names-in-front bitarray           # which counts make each function of the unit exact
gruntz names-in-front --write bitarray   # only this unit's row, from every count
```

`--write` takes the C++ units with a function below 100 and those that have a
row, and compiles each with other counts, comparing every function with
retail as `gruntz match` does. A unit gets a row when some count turns a
function exact and keeps every function that is exact without it. Of the
counts that turn the most functions it takes the longest run, and in it the
count nearest the middle that lowers no unfinished function's score, or the
middle if every count lowers one. Then it builds the units whose count
changed.

- **With unit names** it tries every count from 0 to 511: some minutes a unit.
- **Without**, it first tries 47 counts for each unit: 0 to 15 and every 16th.
  A unit in which no function scores differently with any of them is left
  alone; every other unit gets every count. That is some hours for the tree.

It also says what it cannot do:

- **functions change with the count, none turns exact**: something else is
  wrong with them;
- **want another count than the row**: two functions of the unit turn with
  different counts and no count has both, so names are missing or surplus
  *between* them in the source. That is a question to the source;
  `gruntz names-in-front UNIT` shows what each one allows;
- **would turn a function exact but costs ...**: every count that turns one
  function loses another that is exact now. No row is written;
- **below 100 and lower with N than with 0**: an unfinished function whose
  code changes with the count, too. Its score at the bank dips; its MAX is
  that of its source and stays.

| Column | |
| --- | --- |
| `unit` | the unit of `config/units.toml` |
| `names` | so many names more the compiler counts in front of it, 1 to 511 |
| `fits` | the counts that keep every exact function and turn the same ones |
| `turns` | the functions that are exact with the count and not without it |

`gruntz match UNIT` says for a unit with a row how many functions are exact
only by the table, and names them. The end of `gruntz build` has the sum. Both
say when a function of `turns` is no longer exact: run `--write UNIT` again.
That happens when a header of the unit gets or loses more names than the run
is wide; the middle of a run of 256 leaves about 128 either way.

## What is told, and how

A unit with a row is compiled by `cl /Bx<copy>`, where the copy is
`build/told/<names>/c1xx.dll`: the C++ front end with one dword changed, the
first key it gives a name, 16 + `names` instead of 16
([gruntz.names_in_front.compiler](../../scripts/gruntz/names_in_front/compiler.py)).
The copy is made when a compile first asks for it. The driver, the back end
and everything else stay the pinned toolchain's.

So the unit is compiled as a source with `names` typedefs in front of its
first include would be. Nothing else is told: no name is declared, no memory
is taken, no line moves. A unit without a row has the command line and the
object it always had.

The table is an input of the build graph. Writing it re-emits
`build/build.ninja`, and the count stands on the command line of the unit's
`cl_told` edge, so exactly the units whose count changed are compiled again.
`gruntz walls` tools that compile a unit themselves (`diagnose --source`,
`inline-trace`, `register-trace`, `stack-trace`, `patterns flags`) use the
same copy.

## Limits

- **Only `c1xx.dll` of Visual C++ 5.0 SP3 is known**, by its hash; another
  file is refused. C sources go through `c1.dll` and cannot have a row.
- **512 counts are tried and no more.** Every function seen to turn does so
  within them, but a few functions change with larger counts too
  ([the mechanism](../vc5/names-in-front.md#what-follows-from-the-count)). One
  that never turns from 0 to 511 may turn further out.
- **One count for the unit.** It stands in front of everything. Names missing
  between two functions of a unit cannot be told.
- **A count renumbers the unit's private names** (`$L`, `$S`) and can change
  the order of deleting-destructor thunks in its object, as real names would.
  Function code, data and relocations are otherwise the plain compile's. In
  the units of the table as first written no section stands elsewhere than
  with the plain compiler; `gruntz walls emission --unit UNIT` shows a unit's
  order against retail's.
- **Not every lost match is the count.** A function that does not change with
  any count wants something else: memory the front end took, the order of
  declarations, or its own text.
- **The standalone export is not told.** `gruntz clean` builds with the plain
  compiler, so there the functions of `turns` come out a little differently,
  as they do here without the row: two loads or two registers change places.
- **`gruntz permute state` is not told either**: it compiles disposable
  copies of a source and reports their states against the plain compiler.
