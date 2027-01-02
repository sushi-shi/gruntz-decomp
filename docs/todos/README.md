# Todo ledgers

## Rule exceptions

A 100% match is kept even when its source breaks a project rule (a gate, a
source-modeling rule), and so is a rule-breaking spelling that retail's bytes
positively require below 100%. `rule-exceptions.tsv` records every such
function so the deviation can be revisited deliberately later.

| column | meaning |
| --- | --- |
| `rva` | retail address |
| `function` | mangled name |
| `rule` | the rule or gate the source breaks |
| `deviation` | what the source does instead |
| `note` | why it was kept and what a rule-clean form would need |

Add the row in the same commit that lands the source, together with any
allow entry the gate needs. Remove the row when a rule-clean spelling reaches
the same score.

## Syntactic recovery

`syntactic-recovery.tsv` is written by `gruntz match UNIT... --record`, run on
the source that is going to be committed; without `--record` the command names
the functions and writes nothing. A row is a function an
edit left at the same CUR while its new source hash lowered MAX from
`lost_max` (the peak stays in HIST). The matching loop never works these; a
separate fuzzy syntactic recovery pass looks for a spelling of the current
source that regains `lost_max`, and removes the row when it does.

## State drops

`state-drops.tsv` lists functions whose own statements are evidence-backed
and unchanged, but whose compiled code moved because something in front of
them in the translation unit changed: a rename, a header, a merged or split
file. The source stays as it is. Nobody hunts a spelling for these rows; the
compiler-state tooling takes them, and a row is removed when the function is
back at `lost_max` without a told count (`config/exact/names-in-front.tsv`). Only functions whose best score fell are listed; a dip of an unedited
function below a best score it keeps is already in `config/match_baseline.tsv`.

| column | meaning |
| --- | --- |
| `rva`, `unit`, `function` | the function |
| `lost_max`, `cur` | the score before the change and now |
| `cause` | the change in front of it, and the evidence that its body is right |

## Versions in other builds

`sibling-shapes.tsv` is written by `gruntz sibling census --unmatched --tsv
docs/todos/sibling-shapes.tsv`: for each function below MAX 100 the builds that
hold it unchanged, and per family (Gruntz, Claw, Get Medieval) the version that
says most about the source, with the number of instructions and numbers that
differ. The columns are described in `docs/tooling/sibling.md`.

## Exception tables

`eh-data.tsv` is written by `gruntz verify eh-data --tsv
docs/todos/eh-data.tsv`: the functions whose exception tables differ from
retail's, with the number of states and try blocks on both sides and the first
difference in words. A row at score 100 makes the matched link differ from
retail; a row below 100 says which object the source lacks. Equal functions
are not listed (`--all` shows them). The gate admits a function at MAX 100 only
through `config/cleanliness/eh-data-exceptions.tsv`. `gruntz walls eh <rva>` shows a row in
full.

## The counts of names

`names-in-front-findings.md` is generated (`gruntz names-in-front --findings`): every
function below 100, by what the [counts of names](../tooling/names-in-front.md)
do to it, and which rows of the two lists above come back to their score.
