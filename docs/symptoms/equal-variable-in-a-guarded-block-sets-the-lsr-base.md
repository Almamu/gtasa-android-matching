# The LSR base one off from the original: the guarded block uses the variable the guard compared with

Family: 4.5

**Symptom:** a loop whose row position is an induction variable, where the original bases it on `Start + 1` (an
`if (Selected == i)` block uses it as is, the latch subtracts 1) and ours on `Start` (the block adds 1), 4 bytes
longer and the registers follow. IR surgery shows it is the counter phi's use-list order: the block's `mul` has to
be newer than the latch's `i + 1`. No order of operands, cast or statement shape gets there, because Reassociate
relinks the `mul` early, LoopRotate's SSAUpdater reverses the list and InstCombine relinks the increment last when it
removes the latch's trivial merge phi.

**Try:** compute the guarded block's value from the other side of the guard's `==` (`TopBox = StartingYPos +
ListSelection * NewLineSize + 1` inside `if (ListSelection == OptionProcessing && ...)`). The IR then multiplies the
loaded `ListSelection` until GVN's `propagateEquality` replaces it with the counter in the dominated block, after
InstCombine, so the `mul` becomes the counter's newest use and LSR picks the original's base. The code is the same
either way. `CMenuManager::DrawControllerBound` (#57). Check a guess quickly from the final IR
(`-S -emit-llvm -Xclang -emit-llvm-uselists`): the wanted user must come first in the phi's `uselistorder`.
