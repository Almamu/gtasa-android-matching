# Strings loaded with `ldr`/`add pc` in the original but `adr` in ours

Family: 4.1

**Symptom:** a function's string arguments come from the function's own constant pool in ours (`adr r1, ...`,
LLVM's constant promotion) where the original loads their addresses (`ldr r1, [pc, #...]; add r1, pc`); the rest of
the code is the same, but the function is longer or shorter and the pool differs.

**Try:** draft the other functions of the unit that use the same strings first. LLVM only promotes a string into a
function's pool when no other function in the unit uses it. `CStats::BuildStatLine`'s format strings (`"%d:0%d"`,
`"FEST_OO"`, `"%.2f"`...) were promoted while `ConstructStatLine`, which inlines it, was missing from the draft;
`BuildStatLine` matched unchanged as soon as `ConstructStatLine` was in.
