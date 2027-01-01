# Cleanup proposals: names retail's jump table gives back

The order of retail's incremental jumps tests a function's whole decorated name
([the jump table](../../vc5/thunk-order.md)). Each row below was found by trying
word lists and signatures on every class that overrides one virtual, or
repeats one member: the proposed name fits the slot of **all** of them, ours
fits few or none. One slot admits a wrong name about once in two hundred, so
four or more slots settle a name and three are strong. Rows with two slots are
the only sensible name among some 24,000 tried.

Check a row with `gruntz verify thunk-order --candidates 'CState::EnterState=?OnEnter@CState@@UAEHH@Z'`,
which reports the whole family, and again with `--class` after the change.
Remove a row when the source has it. Several names can hash alike in every
class (`Exit` and `Init` do), so the meaning still has to agree.

The types are the ones the decorated name spells. An enum of ours where the
row has `int` makes the name a miss as well, so adopting a row means taking
its types too, or keeping the enum and knowing that the slot stays wrong.

## Open rows

None. The families of this list (the states, the application and its windows,
the logics, the status bar items, the network commands, the dialogs and the
protected members of `CPlay`) are in the source. The rules above still hold
for the three lists that continue this one.
