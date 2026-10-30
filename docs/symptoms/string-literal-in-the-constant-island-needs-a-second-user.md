# A string literal in the function's constant island where the original loads it from .rodata

Family: 4.10

**Symptom:** a function passes a string literal (an anim or task name) and ours puts the text in its own literal
pool (`adr` / `.word` bytes after the code), a few bytes longer; the original loads the address from `.rodata`
through a literal-pool word.

**Try:** the original's object had a second user of the same literal, so clang didn't promote it into the
function's constant island. Look for a weak inline copy the unit emits in the original (a class with no key
function: its `Clone`, `Serialize`, destructor are WEAK in the binary's symbol table) that uses the literal, and make
those virtuals inline in the header. `CTaskComplexHitPedWithCar::CreateSubTask` (TaskCollisionResponse.cpp) matched
once `CTaskSimpleHitFromBehind`'s `Clone`/`IsInterruptable`/`Serialize` were inline in `TaskAnims.h`.
