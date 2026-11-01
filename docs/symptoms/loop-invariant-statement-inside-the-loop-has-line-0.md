# Loop-invariant statement written inside the loop has line 0

Family: 4.5

**Symptom:** a value the loop never changes (`DeltaX = Vtx2.x - Vtx1.x`) is computed in the loop's preheader with a
line-0 row and no line of its own, after the loop's entry test (`cmp; blt` past the loop), while the draft computes it
before the loop on its own line. The path that skips the loop then reads the register's old value (the previous
pass's, or nothing at all) in code after the loop that only matters when the loop ran. The draft is smaller (36 bytes
in `CShadows::CastShadowEntityXY`) and its registers differ across the whole function.

**Try:** write the statement inside the loop, at the top of its body. LICM hoists it into the preheader and drops its
debug location (`hoist()` in `lib/Transforms/Scalar/LICM.cpp` of the r15c tree: `I.setDebugLoc(DebugLoc())` for
anything that isn't a call), so a line-0 row in a preheader is the sign of a hoisted statement. `CastShadowEntityXY`
(`Shadows.cpp`) matched once each of its three clip loops computed `DeltaX`/`DeltaY` as the loop body's first
statements.
