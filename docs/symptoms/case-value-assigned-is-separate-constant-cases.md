# A local set to the switch value in a stacked case is separate constant cases

Family: 4.1

**Symptom:** a loop with a `switch` matches but for two registers swapped (a loop counter and a local the cases set),
on arm64 only; the case group `case 0: case 1: case 2: case 3: nCellX = id; ...` gives the same instructions
(`mov w13, w14`). `tools/dwcmp.py --loclists` shows the tell: the original's location list for the local holds only
constants (`=+0 =+2 =+3 =+0 =+1`), never the register the switch value is in, where ours has that register.

**Try:** one case per value assigning the constant (`case 0: nCellX = 0; nCellY = 1; break;` ... `case 3: nCellX = 3;
...`). SimplifyCFG's `ForwardSwitchConditionToPHI` replaces each constant that equals its case value with the switch
condition and merges the now identical case blocks, so the code is the same as the stacked labels, but the phis come
out in another order (and the `dbg.value`s keep the constants). `CHIDJoystickMogaPocket::FindUVsFromMapping` and
`CHIDJoystickIOSExtended::FindUVsFromMapping` matched this way on arm64 (armv7 matched with either).
