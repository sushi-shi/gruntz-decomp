# The number of names in front

Some functions are retail's only for some counts of the names that are
declared in front of them ([the mechanism](../vc5/names-in-front.md)). The
original had some count. Most names of our headers are ours, so our count is
another one, and nothing in a source can say the right number. So it is told
to the compiler, function by function, by a table:

- **The source has every name that it should have.** A proven name, a typed
  enum, a header in its owner's place stays, also when a function falls for
  it. No declaration is added, removed or moved to get a count.
- **The counts go into the table**, `config/exact/names-in-front.tsv`: one row
  for each function that some count makes exact. A count that only raises a
  score gets no row.

A row says nothing about the original's headers, and it is no finding. It goes
away when our own count is one that fits. A table without rows tells nothing:
every unit is then compiled by the pinned compiler alone.

## The command

```sh
gruntz build                                   # first, so that the scores are those of the source
gruntz names-in-front --write                  # the table made again
gruntz names-in-front --write --units-from F   # only the rows of the units listed in file F
gruntz names-in-front --write zbitsetrealloc         # only this unit's rows
gruntz names-in-front --refresh                # after a change of headers: only what stopped fitting
gruntz names-in-front                          # is each row right, and needed? rc 1 if not
gruntz names-in-front zbitsetrealloc                 # what the counts do to each function below 100
gruntz names-in-front zbitsetrealloc --counts 24-40  # its score with so many names more
gruntz walls diff RVA --count 40               # a function as it compiles with 40 names more
gruntz names-in-front --state-drops [UNIT...]  # which lost scores a count brings back
gruntz names-in-front --findings               # docs/todos/names-in-front-findings.md made again
gruntz names-in-front --prove zbitsetrealloc         # the told compiler against the plain one
```

`--write` takes the units with a function below 100 and those with a row. The
functions of a unit are searched together, since what one is told changes no
other, and each is compared with retail as `gruntz match` does:

1. the next 2,048 numbers of names in front of everything. Such a number moves
   all names of a function, as missing names in the headers would. A function
   that one of them makes exact is done. If the unit needs more than one of these
   numbers, those up to 8,192 are tried as well;
2. each count alone: the next 512, and one count out of each of the 127
   further windows of 512, which together are the 65,536 values that the sixteen
   bits of a hash have;
3. while none is exact, the whole of each window that gave other code, and every
   count at which key 65,536 falls between two names of the function; then the two
   counts together, each code of the one with each of the other;
4. while none is exact, both counts moved by the same number, as real names in
   front of the function move them;
5. while none is exact, the names in front: their keys, all moved together by -256
   to 255 and into the other windows, alone and with the two counts;
6. for a function that is exact somewhere, the numbers of step 1 up to 8,192. If
   none fits, the whole window of each kind around the exact place. The told
   count is the middle of its run.

**What "no count" means.** A function that the findings call never exact, or
changed by no count, went through steps 1 to 5. So for each of the two counts
alone, for both moved together and for the names in front, every window of the
65,536 values was entered, and searched whole where it gave other code than ours.
A told count may have any of these values; there is no limit at 511. Not tried
are the further pairs of two counts that only together give another code.

Of each different code that comes out, the one comparison with retail is that
of `gruntz match`; of more than 48 codes of one function, the 48 that differ
from retail in the fewest bytes get it.

Then it builds the units whose rows changed.

`--refresh` is for a tree in which a header or the prelude changed, or functions
were renamed. It checks every row and drops those whose function is exact
without one. Then it searches only the units with a row that is not exact any
more, or with a function that has left exact (MAX 100, and below it now). A
told count is an absolute number, and a verdict of a search is about all its
values, so both outlive most changes in front of a function. A unit whose own
source file changed since its search is searched again. Use `--write` after work
on functions that were below 100 before.

- **It says what it does.** One line as a unit begins, one for each round of
  trials with its size, one every 20 seconds within a round, and the unit's
  result.
- **It is cheap.** The front end runs once for a unit. The back end of a search
  compiles a function as often as it has counts, in one process, one copy behind
  the other in the function's section: 64 counts cost little more than one.
- **How long it takes.** A unit takes from ten seconds to some minutes; `gruntzmgr`, with the
  largest functions, and `ddrawshadeblit`, with hundreds of different codes, take
  the longest. The tree takes from 40 to 75 minutes at `-j 10` on a machine that is
  busy with other lanes, a refresh after a change of the prelude about ten, and
  the check of all rows half a minute.
- **A run that is stopped goes on where it was.** The trials of a unit are
  kept in `build/told/trial/<unit>.json` and used again as long as the unit's
  source, the headers it reads, its flags and its retail object are the same.
  The table is written when the last unit is done. `-j N` sets how many
  compiles run at a time. Nothing else stays on the disk.
- **One compile has 1,200 seconds.** One that takes longer is stopped and the command ends
  with a message; `--time-limit SECONDS` raises it.

`--state-drops` reads `docs/todos/state-drops.tsv` and
`docs/todos/syntactic-recovery.tsv` and says for each function whether a count
brings it back to its lost score, whether it is back without one, or the best
score that any count gives. A row whose function was renamed or moved is found
by its address in the bank. It writes nothing.

`--findings` sorts every function below 100 by its best banked score (is it
proven by a count, or brought back by one), and into those that are exact with a
count, those that change and are never exact, and those that no count changes,
and lists the numbers of names that are missing in front, unit by unit, in
[names-in-front-findings.md](../todos/names-in-front-findings.md).

## The table

| Column | |
| --- | --- |
| `rva`, `unit`, `function` | the function; its address finds it again after a rename or a move |
| `names` | so many names are counted in front of the function: the key of its first own name, a parameter or a local |
| `made` | so many when the back end begins it: the first key of a name that the back end makes for it |
| `names_fit`, `made_fit` | the run of counts around the told one that do the same |
| `headers` | `KEY=NAME`: the keys of names declared in front, where the function looks at them |
| `together` | the address of the function whose `names` tells everything for this one: itself or another |
| `without` | the function's score without the row |

`-` leaves a count as it is. A row tells only what the function needs:

- **`names`**, when an order within the function's own text is wrong: two fields
  of `this`, of a parameter or of a local. It is needed in most rows.
- **`made`**, when the order is between names of a body that is expanded in the
  function, or between those and its own.
- **`headers`**, when the order hangs on a name that is declared in front, such
  as a global.

Where a function needs one of them and another would change it as well, the row
tells that one too, with our own number, so that it stays. **A row makes its
function exact, or there is none.** No row raises a score short of that; the
check fails for a row whose function is not exact.

All of them are whole numbers and not differences to ours. So a row goes on
fitting when a header gets a name or the function in front gets a local, and an
edit of one function leaves the rows of the others alone. What moves a row is the
function's own text.

**As few numbers as will do.** Each told number is a forced decision. Names that
are missing in front of a unit move the keys of everything behind them by as
much. So where such a move makes a function exact, that is what the table tells:
the function has the number as its `names` and its own address in `together`, and
all its keys, of own, made and header names, count as much higher as that number
is above our own. Where one move does for several functions of a unit, it is told
once: the function that is compiled first has the number, and the others have its
address in `together`. The search looks for the move that fits the most functions
of a unit, then for the next. Among the moves that do as well it takes one that
fits other units too. Functions without a row are compiled as the plain compiler
compiles them, and a function that no such move makes exact has a row with the
counts that it needs, each told by itself.

The command ends with the different numbers of the tree: so many names more in
front, and the units in which they make functions exact. A number that fits many
units is a hint about the headers that these have in common, and a number for one
function is not. The check, the end of a build, `gruntz verify status` and the
README say how many functions are exact only by the table, and by how many told
numbers.

When a function between two members of a group gets or loses names, the one
moves against the other. Then the check names it, and `--refresh` finds the
numbers again.

**Names of headers.** Some functions compare the key of a name that is declared in
front of them, such as a global, with that of another or with one of their own.
Such names have no count of their own: each has its key, and a name that comes
or goes in a header moves those behind it. The search recognises these functions
by moving the keys of all names in front at the place that it is about to tell. If
the code changes, it asks the back end which of them the function looks at and
moves one after the other. Each that matters is told its key, also when that is
our own, and from then on no header can move the row. Functions of a unit that
need the same name moved get the same key for it where one fits them all. The
check treats these rows like the others; its message for one that is no longer
exact has the told keys.

`gruntz match UNIT` says for a unit with rows how many functions are exact only
by the table, and names them. The end of `gruntz build` has the sum. Both say
when a function with a row is not exact: run `--refresh`, or `--write UNIT` for
your own unit. Both also follow a rename by the function's address; until then
the row has the old name and the compiler nothing to tell.

## What is told, and how

A unit with a row is compiled by `cl /B2<copy>`, where the copy is
`build/told/<digest>/c2.exe`: the back end with eight jumps into a section of its
own, which holds the unit's rows
([gruntz.names_in_front.compiler](../../scripts/gruntz/names_in_front/compiler.py)).

- Where the back end takes its next function, it is looked up by its decorated
  name. Without a row nothing is added to anything from there on.
- Where a key becomes the hash that orders operands, or the number of a list,
  the key of an own or a made name counts as if the function's counts were the
  told ones, and a name in front has the key that the row tells for it.
- Where the names of the function, or of a body that is expanded in it, are
  walked in the order of their keys, they are walked in that of the told ones.

The keys themselves stay, and so do all other uses of them. The driver, the
front end and everything else are the pinned toolchain's. Nothing is declared,
no memory is taken, no line moves. A unit without a row has the command line
and the object it always had.

The table is an input of the build graph. Writing it re-emits
`build/build.ninja`, and the counts stand on the command line of the unit's
edge, so exactly the units whose rows changed are compiled again. `gruntz
walls` tools that compile a unit themselves (`diagnose --source`,
`inline-trace`, `register-trace`, `stack-trace`, `patterns flags`) tell the same.
`gruntz clean` puts a unit's rows into the exported project's `build.json` and
ships `gruntz.names_in_front.compiler` with it, as long as the table has a row.

## The proof

`gruntz names-in-front --prove UNIT...` compiles and compares:

- **Nothing told, nothing changed.** With a row that names no function, the
  told copy makes the plain compiler's object, byte for byte.
- **A told count is what real names do.** In a copy of the source, `typedef`s
  stand in front of every function, another number of them each time, which
  gives each function other counts, and other keys to what the source declares
  in front of it. The plain compiler's code for a function there is the code that
  it has from the unchanged source when it is told these counts and keys. Four such sources are made for a unit, one of them with 12,000
  names more, and for a unit without a precompiled header a fifth with the names
  in front of everything, which moves the headers' names.
- **One function at a time.** Telling a function changes the code, data and
  relocations of no other.

It holds for every unit, apart from the two limits that say so below.

The check without arguments does the last for the rows of the table, all of a
unit together.

## Limits

- **Only `c2.exe` of Visual C++ 5.0 SP3 is known**, by its hash; another file is
  refused.
- **Names of headers move together in the search.** A function that is exact only
  when names are missing between two headers, so that one of its names moves and
  another does not, is not found. The table could tell it.
- **The names of an expanded body** are walked in the order of the keys they have
  where the body is defined, which turns where these pass a multiple of 1,024. No
  row tells that. The proof meets it in `CGruntzMgr::OnCommand`,
  `CDDrawShadeBlit::BlitShadedForward` and `CDDrawShadeBlit::BlitShadedMirrored`:
  some numbers of real names give them code that their counts alone do not.
- **A told function can turn a later one.** With other code it may need another
  number of names of the back end, and then every function behind it in the unit
  starts at another `made`. That turns a function only if it stands at the edge
  of a run; telling `CGrunt::MoveTo` some counts turns `CGrunt::Init`. The check
  compares every other function of a unit with the plain compiler's and names
  one that changed.
- **Not every pair of counts is tried**
  ([what a verdict covers](#the-command)): there are more than four thousand
  million.
- **Private names.** The back end numbers its labels (`$L`, `$T`) with the same
  counter, so a told function can renumber those of later ones. They are
  static and reach no image, and the comparison rewrites them on both sides.
- **A source of another name.** `gruntz match --try` tells a trial the rows of
  the build. A function that the trial renames has none there.
- **Not every lost match is the count.** A function that does not change with
  any count wants something else: the order of declarations, or its own text.
- **The order of type records and deleting destructors** follows addresses in
  the front end ([the rule](../vc5/comdat-order.md)), not the counts told here.
