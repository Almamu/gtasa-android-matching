# A second test on the same value, nested in the first test's branch

Family: 4.2

**Symptom:** the original reloads a static float right before comparing it (`vldr s2; vcmp s2, #1.0`) and the path
that skips the first block never reaches that comparison; ours compares a value carried over from before the block
(a phi kept in a callee-saved register), and the skipping path tests it too. Or the original keeps a redundant integer
test in front of another (`cmp r4, #0; blt` before `cmp n + 1, #2046; bne`) that ours folds away.

**Try:** nest the second test inside the first one's block instead of after it. `CWaterLevel::RenderWaterFog` returns
on `fWaterFogInsideFader == 1.0f` inside its `if (fWaterFogInsideFader > 0.0f)` block (the line table's column puts the
test one level deeper than the block's statements); LLVM can't thread a float test across the merge, so after the
block it stays on both paths. In the same function the vertex-buffer flush is `if (n > 0) { if (n == maxVertices)
... }`: the outer test sits at the column where an `if` condition starts (an `&&` would put the first operand at the
operator's column), and as a separate branch it isn't merged into the equality.
