# Arithmetic with no line after a join was sunk from both arms

Family: 4.11

**Symptom:** The function is several instructions longer than the original and its frame larger, because values stay
live across calls and get spilled. The original computes them right after an `if`/`else`, under line 0, well before
the statement that uses them; ours computes them at the use.

**Try:** Line 0 right after a join means the code was in both arms and SimplifyCFG sank it, as the merged location
has no line (the same as hoisting: `docs/symptoms/stores-with-no-line-before-a-branch-were-hoisted.md`). A load at line
0 before the branch is the arms' common start, hoisted. Count the lines between the arms: three each means three
statements. `CWeather::RenderRainStreaks` (#1806): `x`, `y` and `z` are assigned in both arms of `if (i & 1)`, each
`xCoor[i] - 0.1f * Wind * WindDir.x` with `Rain` in the other arm, and the `vec` temporary between them goes.
