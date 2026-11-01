# Each case of a switch repeats the same statements (tail-merged into a line-0 run)

Family: 4.1

**Symptom:** ours is shorter by a block or more and has one copy after an `if`/`switch`, where the original tests
`x == 2` (`uxth`), then `x == 1` and `x == 0` (`sxth`), and each case's block has only its first two or three
instructions on its own source line (6 lines apart in the line table: `case`, four statements, `break`) before
branching into a shared run of `0:` rows. A value outside the cases skips the copy entirely.

**Try:** a `switch` whose cases each repeat the statements (`case 0: copy; break; case 1: copy; break; case 2:
interpolate; copy; break;`): branch folding merges the identical tails, which is why they carry line 0. The line
numbers of the cases' first rows and the gap between them give the case order and length
(`CShadows::CastShadowEntityXY`'s three Sutherland-Hodgman passes, `docs/journal/2026-11-01-0323-shadows-traces-75.md`).
