# A named temporary in one branch swaps registers in a later loop

Family: 4.9

**Symptom:** two `movs` before a loop are swapped (the loop header's phis in the other order), far from anything
that differs in the source. `tools/dwcmp.py` reports an extra local in an earlier branch.

**Try:** drop the temporary the DWARF doesn't have and assign the function's own local, as the DWARF does.
`CCam::Process_DW_BirdyCam` (`Camera.cpp`) matched once the lerp factor went into its `t` (line 18233) instead of a
block-local `float s`. Likewise `CTheScripts::UseSwitchJumpTable` (`script11.cpp`) only matched with `Bool8 bFound;`
declared before `UInt8 Lowest, Highest, CurrentCheckIndex;` (DWARF lines 194 and 195), after about 100 loop shapes
that didn't.
