# Lane `hard3`: what the shade blit unit asks for in front of its converters

No source changed. The lead of lane hard2 ("223 to 311 names made more behind `EncodeRle16`") was
read wrongly in one point, and measured it comes out as a count of the unit's headers, which no
source of ours can say. No natural set of written-out members comes near it; the two sets that
fitted by price are refuted by the bytes of the functions they touch. So the two shaded blits rest
with `ShadeBlt`, and the three converters can share one told number.

## What the witnesses ask for, measured

`gruntz names-in-front ddrawshadeblit --counts 0-520` (80 seconds) shifts each function's own
names, its made names and the header names it reads separately. Without the table's rows:

| function | moves with | exact (or best) with so many more |
| :-- | :-- | :-- |
| `ConvertRow` 0x14c9f0 | its own names | 149, 167–173, 181, 199–205, **277**, 295–301, **309**, 327–333 |
| `ConvertRowMirrored` 0x14cfc0 | its own names | 272–287, 304–319, 336–351 ... 496–511 |
| `ConvertRowDoubleForward` 0x14d5e0 | its own names | 180–186, 188–194 ... 276–282, 284–290, 308–314, 316–322 ... 412–418 |
| `ConvertRowDoubleMirrored` 0x14d950 | its own names | 5–7, 13–15, 37–39 ... 109–111, then 389–391, 397–399 ... 517–519 |
| `BlitShadedForward` 0x14a200 | made names only | best 99.35 at 251, 257–259, 279–283, 289–291; never exact |
| `BlitShadedMirrored` 0x14b770 | made names only | best 96.71 at 235–310; never exact |

- The converters hang on their **own** names, that is on the keys the front end has given out in
  front of each of them, and not on made names. Three of the four agree on **277 and 309**.
- Real names show where they may stand (dummy declarations in a trial, never kept):
  - **309 in front of the whole unit** (`gruntz match ddrawshadeblit --count 309`, also 789 and
    1301): `ConvertRow`, `ConvertRowMirrored`, `ConvertRowDoubleForward` are exact without rows and
    `EncodeRle16` and every other exact function stay exact: 19 exact, 4 up, 1 down.
  - 277 in front of the whole unit breaks `EncodeRle16` (99.05) and leaves `ConvertRow` at 99.04,
    because the header names it reads move too.
  - 277 between `EncodeRle16` and `ConvertRow` (in front of `BlitAt`, or in front of
    `ConvertRow`): the same three exact, `EncodeRle16` exact.
- `ConvertRowDoubleMirrored` does not join: with either placement it is at 94.46, and it wants 80 to
  122 more than its twin. Its statements differ from `ConvertRowDoubleForward`'s only in the place
  of `dstPix` against the `memcpy`, which gives no key; its windows are its own matter.
- The blits: with 309 in front, Forward is at 98.63 and Mirrored at 96.14. Forward would want 18 to
  20 or 26 to 30 keys fewer made in front of its first expanded converter; with 277 behind
  `EncodeRle16` it is at 99.34 and would want 2 to 6 more.

## The prices

Front-end keys, read as the key of `ConvertRow`'s local `red` (`gruntz walls keys 0x14c9f0 --quick
--count 0 --try FILE` prints `red #40083 (its own)`) with one unused static function in front of it:

| construct | keys |
| :-- | --: |
| a function with its body | 2, and 1 for each parameter and local |
| `if`, with or without braces, also `if (c) { return; }` and `if (c) { break; }` | 1 |
| `else` | 1 more |
| `while` | 3 |
| `for` | 3 (and 1 for a variable declared in it) |
| `switch` with two cases and their `break` | 6 |
| a block, braces, `&&` in a condition | 0 |

So the control flow of every function in front counts, not only its declarations: a loop's second
bound as `if (...) { break; }` is one key more than joined with `&&`.

Back-end keys: one expanded `CopyRow` makes 4 (`this` and three parameters) or 6; Forward's window
fits both and no closer reading was made. An expanded body's labels are numbered from the same
counter: the two converters expanded in Forward lie 83 keys apart.

## The sets

Three sets were priced and seven compiles made of them (beside the dummy names above).

| set (all places of one kind) | price | fits | compiled | result |
| :-- | :-- | :-- | :-- | :-- |
| `CopyRow` is no inline, the five runs call `memcpy` | 20 made keys fewer (or 30) | Forward's 18–20 fewer with 309 in front | 2 (own count, 318 in front) | Forward reaches its best 99.35 as priced, but **`BlitCopyForward` falls to 97.09**: its own bytes want the inline |
| `CopyRowMirrored` is text in place | 30 made keys fewer | Forward's 26–30 fewer | 1 | **`BlitCopyMirrored` falls to 84.09**: its own bytes want the inline |
| the loops' second bound joined with `&&` (11 loops; lane g2 had it in Forward) | 1 front-end key fewer each | no: the converters want 277 or 309 more | 4 (copy blits: 5 loops; all: 11; each at its own count and with 309) | same code in all four blits; the converters' names move by -5 and -11, away |

Nothing in the six functions between `EncodeRle16` and `ConvertRow` can hold 277 keys: their whole
control flow is of that size (an `if` is 1, a `while` 3), and a member written out saves made keys,
not front-end ones. The 277 or 309 are names of headers.

## What follows

- **For the refresh of the told counts**: `ConvertRow`, `ConvertRowMirrored` and
  `ConvertRowDoubleForward` are exact together, with `EncodeRle16`, at one number in front of the
  whole unit (309 today; 789 and 1301 do the same). One number for three functions is stronger than
  three rows, and it says the unit's prelude is short by that many names modulo 512.
- **For the blits**: with that number settled their rest is 18 to 30 back-end keys (Forward) and an
  order by temporaries in each; both copy helpers are settled as inline members by the copy blits'
  own bytes, so the rest is not in them. `BuildRle` (98.58) stands in front of them and is not
  exact: what it expands (`CByteArray::Add` three times, `GetSize`, `GetAt`, `CSize`) is in the count.
- `ConvertRowDoubleMirrored` needs a reading of its own.

## For the tools

- `gruntz names-in-front UNIT --counts A-B` is the fast instrument (one compile of the front end);
  the plain `gruntz names-in-front ddrawshadeblit` did not end in 25 minutes.
- `--counts` lists only functions below 100; for a witness that is exact today (`EncodeRle16`) the
  window had to be read with `gruntz match --count N` one number at a time.
- The key of a function's own name is printed only by `walls keys` and only for a function with a
  wrong order. A `gruntz names-in-front UNIT --keys` that prints each function's first key in a trial
  would make the prices of constructs a one-line measurement.
