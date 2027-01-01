# The home of an untouched object shows the order of the locals' names

`cl` hands a function's locals to the back end scope by scope, outer scopes
first, and inside one scope in the order of a hash table over their names. It
is the table of the [global walk](../data-layout.md) with 16 buckets instead of
1024: same hash, buckets ascending, last declared first inside a bucket.

```text
bucket = check16(name) & 0xF
```

The order is normally invisible: the back end packs the frame again. It stays
visible in one place. An object without data whose constructor and destructor
were expanded, MFC's `CWaitCursor`, never gets a home of its own, and its
unwind funclet still addresses the provisional one:

```text
lea ecx,[ebp-120h]          ; 118h (_finddata_t) + 4 + its own 4
jmp ??1CWaitCursor@@QAE@XZ
```

The displacement is the sum of the sizes, each at least 4, of all locals in
front of the object, plus 4. Registers do not matter: a local that lives in one
counts too.

## Use

- Compare the funclet, not the function: the bodies are equal byte for byte
  with any order, and objdiff scores them 100.
- Sum the locals until the displacement fits. That gives the scope of each
  local (a local of an inner block in front of the object does not count in an
  outer one) and which names sort below the object's.
- Then test a name: `check16` is in `gruntz.verify.bss_order`.

Two functions show it. In `FillCustomLevelList` (`CustomWorldDialog.cpp`) and
`CBattlezDlgCustom::DoDataExchange` (`BattlezDlgCustom.cpp`) a cursor named
`wait` (bucket 1) stands first in its scope and gives `[ebp-4]` and
`[ebp-0ch]`. Named `cursor` (bucket 3) it stands behind `fd`, `buf` and
`bContinue` (bucket 2) and gives retail's `[ebp-120h]` and, with the list
box's selection declared in the `else` block, `[ebp-520h]`.

## What it does not establish

A displacement admits every name of the fitting buckets, so it excludes names
and scopes; it does not prove one.
