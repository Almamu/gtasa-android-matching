# A small static const table in the function's literal pool until its other user is drafted

Family: 4.10

**Symptom:** a function indexes a small file-scope `static const` array (a few words) and ours reads it with `adr`
from the function's own literal pool, 4 to 20 bytes shorter; the original loads its address through a literal-pool
word (`ldr rX, =...; add rX, pc`) and the table has its own `.rodata` symbol (`_ZL...`).

**Try:** LLVM's constant promotion (`promoteToConstantPool` in `ARMISelLowering.cpp`) moves a local constant global of
up to 64 bytes into the literal pool when every user is in one function. The original has a second user in the unit
that isn't drafted yet; find it by searching the original's code for `add rX, pc` pairs that resolve to the table, and
draft it. `-mllvm -arm-promote-constant=false` confirms the rest of the function matches meanwhile. TaskAttack.cpp's
`AE_DOUBLE_HIT_DELAYS_MS`: `CTaskSimpleFight::FightHitPed` matched once `CTaskSimpleFight::ProcessPed` (its other
user) was drafted.
