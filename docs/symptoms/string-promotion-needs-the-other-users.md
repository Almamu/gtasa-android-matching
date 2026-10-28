# Strings loaded with `ldr`/`add pc` in the original but `adr` in ours

Family: 4.1

**Symptom:** a function's string arguments come from the function's own constant pool in ours (`adr r1, ...`,
LLVM's constant promotion) where the original loads their addresses (`ldr r1, [pc, #...]; add r1, pc`); the rest of
the code is the same, but the function is longer or shorter and the pool differs.

**Try:** draft the other functions of the unit that use the same strings first. LLVM only promotes a string into a
function's pool when no other function in the unit uses it. `CStats::BuildStatLine`'s format strings (`"%d:0%d"`,
`"FEST_OO"`, `"%.2f"`...) were promoted while `ConstructStatLine`, which inlines it, was missing from the draft;
`BuildStatLine` matched unchanged as soon as `ConstructStatLine` was in.

**Also:** the same goes for a file-level `static const` array: with one user in the draft, ours reads it from the
function's pool (`adr`) where the original loads its address from `.rodata` (`ldr rN, [pc, #...]; add rN, pc`, a
local `_ZL...` symbol). `MultX`/`MultY` in `WaterLevel.cpp` moved out of `CalculateWavesOnlyForCoordinate`'s pool
as soon as `CalculateWavesForCoordinate` used them too.
