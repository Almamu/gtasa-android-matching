# Locals one block shallower than ours after a test: an early continue

Family: 4.11

**Symptom:** every local declared after a test in a loop body (`rand`, `offset`, `left`/`right`/`top`/`bottom`,
`distToPrev`) is one lexical block shallower in the original's DWARF than ours, which nests them in
`if (alpha >= 0.0f) { ... }`; the test branches straight to the loop's `GetNext` at the end (line 1249), and the line
table has no code for the 7 lines after the test.

**Try:** `if (alpha < 0.0f) { prtPtr = GetNext(prtPtr); continue; }` with the rest dedented: the two `GetNext` tails
are tail-merged, keeping the bottom one's line. In `FxEmitterBP_c::Render` that fixed the depths; the code was the
same (the function then matched through `inline-helper-local-type-picks-the-phi-copy.md`).
