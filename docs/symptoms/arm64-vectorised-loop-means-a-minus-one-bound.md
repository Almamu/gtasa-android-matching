# arm64 vectorises our shifting loop where the original keeps a scalar loop

Family: 4.5

**Symptom:** a small `a[j] = a[j + 1]` loop comes out vectorised on arm64 (`ldp q0, q1` / `stur q0` blocks and a
remainder loop) where the original keeps a scalar loop with a 32-bit store index (`strb w10, [x25, w8, sxtw]`) next to
a 64-bit load index, and a 64-bit bound (`sub x24, x24, #1`); armv7 vectorises both, so it matched.

**Try:** the bound is `count - 1` in the loop and the count is decremented after it, not before:
`for (j = choice; j < sizeOfChoicesArray - 1; j++) choices[j] = choices[j + 1]; sizeOfChoicesArray--;`
(`CLoadingScreen::LoadSplashes`, `loadingscreen.cpp`). armv7's line table shows it: the decrement's code is at the
`for` line's column of the `-` (794:38).
