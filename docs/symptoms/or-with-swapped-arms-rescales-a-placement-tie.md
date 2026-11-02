# An `||` with swapped arms rescales a placement tie elsewhere

Family: 4.2

**Symptom:** A function matches but for one block laid out after the wrong predecessor. The
`-debug-only=block-placement` trace shows "non-cold CFG conflict" with integer edge frequencies that tie exactly
(`124 * 0.2` against `31 * 0.8`), and a `!prof` on that branch fixes it, but no shape of that branch's own test does.
The tie depends on the integer scale (the rarest block gets 8), so it can come from any branch that sets the rarest
block's frequency. Here the rarest block sat under an `if (x != K && !flag) { ... } else y = a;` whose `!` the line
table doesn't show: the flag's load has the column right after the operator's, where `!flag` would put it one later.

**Try:** Write the test the other way round with the arms swapped: `if (x == K || flag) y = a; else ...`. The code is
the same, but the block under the tests comes out at 0.6 times the frequency (it became the rarest block), which
moved the tie. Check `tools/lines.py --cols` for which form the columns fit, then sweep `!prof` weights over the IR's
branches (a branch whose weights flip the tie at 3:5 or 5:3 is a candidate) and try the source forms that change
those branches. `CPlayerPed::ProcessControl` (#1217): `if (m_fLookHeading == 999999.0f || m_nPedFlags.bIsDucking)
fCamHeading = fLimitAngle1; else if (Abs(...) < Abs(...)) ...` instead of the `!= && !` form with a nested if/else (the
select's line comes after the `Abs` line, as an `else if`'s assignment puts it).
