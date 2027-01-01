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
away when the names in front are found. A table without rows tells nothing:
every unit is then compiled by the pinned compiler alone.

## The command

```sh
gruntz build                                   # first, so that the scores are those of the source
gruntz names-in-front --write                  # the table made again
gruntz names-in-front --write --units-from F   # only the rows of the units listed in file F
gruntz names-in-front --write bitarray         # only this unit's row, from every count
gruntz names-in-front                          # is each row right, and needed? rc 1 if not
gruntz names-in-front bitarray                 # which counts make each function of the unit exact
gruntz names-in-front bitarray --counts 24-40  # only these counts, and the score with each
gruntz names-in-front --state-drops [UNIT...]  # which lost scores a count brings back
```

`--write` takes the C++ units with a function below 100 and those that have a
row, and compiles each with other counts, comparing every function with
retail as `gruntz match` does. A unit gets a row when some count turns a
function exact and keeps every function that is exact without it. Of the
counts that turn the most functions it takes the longest run, and in it the
count nearest the middle that lowers no unfinished function's score, or the
middle if every count lowers one. Then it builds the units whose count
changed.

- **Units named on the command line** get every count from 0 to 511: some
  minutes a unit.
- **The tree, or the units of `--units-from FILE`** (one a line or several,
  `#` starts a comment), first get 47 counts each: 0 to 15 and every 16th. A
  unit in which no function scores differently with any of them is left
  alone; every other unit gets every count. That is some hours for the tree.
- **It goes unit by unit and prints one line for each** as it is done: the
  count, its run and what it turns, or why there is no row.
- **A run that is stopped goes on where it was.** The trials of a unit are
  kept in `build/told/trial/<unit>.json` and used again as long as the unit's
  source, the headers it reads, its flags and its retail object are the
  same. The table is written when the last unit is done. `-j N` sets how many
  compiles run at a time.
- **It cleans up.** Each count needs its own copy of the front end and of each
  precompiled header, 3 GB for all 512. They are deleted when the command ends
  or is stopped; the ones the table tells stay for the build. The trials are a
  few kilobytes and stay.

`--counts A,B,C` tries a few chosen counts and 0 instead of all, and prints for
each function that moves its score with every one of them. `24-40` is a range.

The line of a unit says what the tool cannot do, too:

- **functions change with the count, none turns exact**: something else is
  wrong with them;
- **want another count**: two functions of the unit turn with different
  counts and no count has both, so names are missing or surplus *between*
  them in the source. That is a question to the source;
  `gruntz names-in-front UNIT` shows what each one allows;
- **no row: ... each such count costs functions that are exact now**: every
  count that turns one function loses another;
- **below 100 and lower than with 0**: an unfinished function whose code
  changes with the count, too. Its score at the bank dips; its MAX is that of
  its source and stays.

`--state-drops` reads `docs/todos/state-drops.tsv` and
`docs/todos/syntactic-recovery.tsv`, searches the units of their functions
(all of them, or the named ones) with every count, and prints for each row
the counts that bring the function back to its lost score, that it is back
without a count, or the best score any count gives. A row whose function was
renamed or moved is found by its address in the bank. It writes nothing; the
rows that come back to 100 are the ones `--write` would turn.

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
  Function code, data and relocations are otherwise the plain compile's.
  `gruntz walls emission --unit UNIT` shows a unit's order against retail's.
- **Not every lost match is the count.** A function that does not change with
  any count wants something else: memory the front end took, the order of
  declarations, or its own text.
- **The standalone export is told too.** `gruntz clean` puts a unit's count
  into the project's `build.json` and ships `gruntz.names_in_front.compiler`
  with it, as long as the table has a row; without rows neither is there.
- **`gruntz permute state` is not told either**: it compiles disposable
  copies of a source and reports their states against the plain compiler.
