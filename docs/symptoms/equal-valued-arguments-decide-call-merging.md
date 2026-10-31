# Equal-valued but different arguments decide which calls merge

Family: 4.4

**Symptom:** a function that makes the same calls in several branches is shorter than the original: ours merges
(sinks or tail-merges) two branches' calls, or their whole argument setup, that the original keeps apart.

**Try:** decode each call's arguments in the original (registers, `[sp, #N]` stores, incoming `[r7, #N]` slots) and
compare with the draft's: the source can pass a different variable that holds the same value in that branch (`Y2`
for `Y1` when the two vertices share a line, `X3` for `X2`), or even a different expression, and that keeps the
branches' code distinct. `CWaterLevel::SplitWaterTriangleAlongYLine` matched with `Y2` as the first triangle's second
Y, `X3` as the third triangle's third X and `Interpolate(P1, P3, I)` (not `P2, P3`) as one rectangle's second corner.
Each one is what the game does, so it matters for the port too.
