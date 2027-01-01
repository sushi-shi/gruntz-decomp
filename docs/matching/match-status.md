# Match tracking

Run inside `nix develop`:

```sh
gruntz build
gruntz verify status
gruntz walls inventory
```

[config/match_baseline.tsv](../../config/match_baseline.tsv) records banked progress.
The current report is generated from a real build, not maintained in prose.

- `cur_pct`: score at the banked snapshot.
- `best_pct`: best observed score associated with that implementation fingerprint.
- `hist_pct`: historical peak across implementations, indicating known headroom.
- `src_hash`: source fingerprint ([what counts as an edit](#what-counts-as-an-edit)); `cpp:` denotes a coarser fallback, not proof of a function edit.
- `state=absent`: a retained historical row currently unscored, not silently erased.

The [verifier](../../scripts/gruntz/verify/verbs.py) separates fresh below-bank
regressions from carried ones, unbanked losses, and hard report failures.
`gruntz verify check` runs the gate; `--strict` also rejects carried
regressions. Use its actual output rather than inferring a verdict from the
aggregate exact count or fuzzy percentage.

`gruntz verify bank` is an explicit ledger-writing operation. Review and stage
the corresponding source snapshot first; do not bank an unexplained mismatch.
A build writes neither the README score block nor the ledger: `gruntz verify
bank` writes both, and `gruntz verify readme` the block alone.

A row belongs to a retail address. A function that was renamed or moved, and a
private helper the comparison names by its content (`$anon_data_...`), is found
again there and keeps its scores.

## What counts as an edit

`best_pct` is the best score of one source, and an edit starts it again. The
[fingerprint](../../scripts/gruntz/verify/fingerprint_text.py) says what an
edit is. It is a hash of the function's tokens, from its `RVA()` label to its
closing brace, in the unit's source or in a header:

- **not an edit**: line breaks, spacing, comments, and a rename of anything the
  function mentions. Each distinct identifier counts by its place (#1, #2, ...
  in order of first appearance); type and macro names are identifiers;
- **an edit**: another statement or order, another literal, operator or
  keyword, and a built-in type in the place of a named one.

So when a rename changes compiled code, the function shows as a dip with its
MAX held. Two limits follow from counting places:

- one name put for another everywhere in a function (`m_a` for `m_b`, `i32` for
  `u32`, one callee for another) reads as a rename. If such a change lowers the
  score, the gate calls it a dip, not a regression: read the functions
  `gruntz match` lists as moved;
- a rename that gives two things in a function one name, or one name two, reads
  as an edit.

A function without a text of its own (an `RVA_COMPGEN` label, a private helper)
gets the same hash of its unit's whole source, tagged `cpp:`.

A hash without the tag `n1:` was made from the lines as they are written. It is
still compared with today's lines. `gruntz verify fingerprints --migrate`
writes every row of the ledger, and every current row of
`config/codex_wall_reviews.tsv`, by today's rule, from the text the row was
banked for; it changes no score and refuses when a text is missing. `--dry-run`
prints the counts.

An exact score is evidence about the compared body and referents, not proof of
all source identities, callers, or runtime behavior. A historical peak is not a
current-source proof. Keep per-function work state in the derived inventory and
the existing ledgers rather than adding another report to `docs/`.
