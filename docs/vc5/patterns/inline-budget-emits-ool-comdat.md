# An inline can have expanded and out-of-line uses

A caller may contain both an expanded helper body and calls to its out-of-line
copy. That is compatible with an ordinary inline definition; it does not by
itself require separate APIs or manually expanded source.

The [recorded VC5 probes](https://github.com/sushi-shi/gruntz-decomp/blob/b27b05deb249e4cacbb29f55f17b469ecfe56f26/docs/patterns/inline-budget-emits-ool-comdat.md)
vary caller content and repeated eligible call sites, observing different
expansion counts. Caller context and nested expansion matter. The repository's
[inline model](../../../scripts/gruntz/walls/inline_model.py) is a conditional
predictor derived from a sibling compiler and calibrated on selected VC5 probes,
not a proof of every VC5 inlining decision.

Check resolved call targets and ordered sites, including tail jumps. Confirm
eligibility separately; [template members](vc5-template-members-inline-without-inline-keyword.md)
are an exception to a keyword-only /Ob1 rule. An /Ob0 comparison helps expose
boundaries, but optimization can still merge or remove sites.

A locally defined COMDAT supports body availability. An undefined or absent
symbol does **not** prove the body was unavailable: another site may expand,
a nested site may remain external, or delinking may obscure the provider.

An all-expanded harness is saturated, not proof of a zero-cost helper.
Calibrate a partially rejecting case before inferring a budget; do not equate
machine-code bytes with the compiler's internal size estimate. A missing call
can also be tail merging or dead-code elimination.

A later candidate site can decide a nested expansion without spending anything.
Observed in `CShadeTableCache` (real MFC `CArray`): `m_arr.Add(t)` expands
`SetAtGrow` and `SetSize` when `Add` is the caller's last candidate site, but
keeps `SetSize` out of line, as retail does, once a one-line accessor
(`u8* data = t->GetData()`) follows it. Removing only that accessor restores the
expansion. Reverse-audit signature: an unrelated helper that "wins" by adding
inline sites after the container call (three `Min<float>` sites did this in
`HsvShiftTable`) can be standing in for the missing accessor.

Member construction spends the same budget. Giving a member type a user-declared
constructor, even an empty inline `T() {}`, adds a construction site for every
such member of the enclosing class. Observed: with ctors on `CPoint` and
`DoubleVector3`, `CMotionMgr::InitializeDefaults` stopped expanding into the
`CProjectile` constructor, and `walls diagnose` reported an inline/call-set gap.
When an exact constructor degrades that way right after a member type gains a
constructor, suspect that retail's type is an aggregate. That is a clue for the
type model, not proof that no constructor exists anywhere.

A caller that contains hand-expanded copies of a function which it also calls
is the same signature seen from the source side. `CDDrawShadeBlit`'s two
shaded blitters held transcribed bodies of the four row converters beside real
calls to them; declaring the converters `inline` and calling them at every
site reproduced retail's expanded/called split in both callers (VC5 expands a
later-defined inline body). The split then acts as a size check on the callee:
making one converter's source more compact moved an extra site from call to
expansion, so a spelling change that flips the pattern changed the callee's
cost, not only its bytes.

Functions compiled under `#pragma optimize("", off)` call every inline
out of line. A tiny method whose only callers are such functions, placed among
the TU's other emitted inline copies, is a header inline: `CDirectDrawSurface::Unlock`,
`GetWidth`, `GetHeight` and `Scale` are called only by the `/Od` RLE decoders,
and the optimized sites expand them.
