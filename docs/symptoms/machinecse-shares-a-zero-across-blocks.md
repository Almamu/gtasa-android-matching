# MachineCSE shares a zero across blocks

Family: 4.9

**Symptom:** Same size and instructions, but ours keeps a constant (here `mov.w r8, #0`) in a callee-saved register
from a block that needs it for a libcall argument (`__aeabi_ldivmod`'s high word) down to stores in the next block,
and spills some other long-lived value to make room; the original materialises the constant again in the store
block (`movs r3, #0` near its top) and keeps the other value in a register. `-debug-only=machine-cse` shows the
store block's `t2MOVi 0` CSE'd with the earlier one: MachineCSE only refuses a cheap constant from a block that
isn't the immediate predecessor (or whose register feeds a PHI).

**Try:** first confirm that the CSE is the whole difference before hunting source shapes: copy
`build/clang-r15c-src` into the scratchpad, patch `MachineCSE::isProfitableToCSE` to return false for a
move-immediate of 0 from another block when an environment variable names the function, build it with
`tools/build-debug-clang.sh`'s CMake line (Unix Makefiles if ninja isn't in the shell; about 15 minutes) and compile
the function's IR round trip with it. In `updateUsage` (Telemetry.cpp) that reproduced the original's store block
exactly but left a second, separate allocation difference (unmatched; see `config/nonmatching.csv`), which
`!prof` branch weights on the IR round trip narrowed down further.
