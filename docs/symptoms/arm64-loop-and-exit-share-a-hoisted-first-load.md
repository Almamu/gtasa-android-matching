# A load in the loop header that the code after the loop reuses: both start with it

Family: 4.5

**Symptom:** arm64: a loop body and the code after the loop both compute the same expression from a global
(`CPostEffects::UnderWaterRipple`: `Sin(time * speed + y * freq)`). In the original the global is loaded in the loop
preheader and again at the latch (both copies on the loop condition's line), and the code after the loop reuses the
converted value; ours loads it in the body and again after the loop (16 bytes longer). `tools/locals.py` shows the
inlined getter's only range in the preheader.

**Why** (the hoisting step is unconfirmed: check with `-mllvm -print-after-all`): the load sat in the loop *header* before loop rotation (rotation copies the header into the preheader and the
latch). It got there through SimplifyCFG's hoisting of identical leading instructions from both successors of the
header's branch: the body and the exit block both *began* with the getter's call and the conversion. With
`y * freq + time * speed` both begin with `y`'s conversion instead, and the shared prefix ends before the load.

**Fix:** put the shared read first in both expressions, as the columns show (`7897:64` for `* speed` before `7897:72`
for `+` and `7897:74` for `y`): `xofs = xoffset * CMaths::Sin(CTimer::GetTimeInMilliseconds() * speed + y * freq);`
and the same after the loop. The rest of that function's difference was statement order (`u` before `v`, the U/V
setters before ScreenX/ScreenY), from the line table. The loop is a `for` whose increment is on the condition's line
(the `y += yoffset` conversion at 7895:58); a `while` gives the same bytes.
