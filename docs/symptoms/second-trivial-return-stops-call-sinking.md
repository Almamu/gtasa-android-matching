# Calls sunk into one before inlining where the original inlines one of them

Family: 4.4

**Symptom:** a function that returns `CreateSubTask(K)` from several branches (and `NULL` from one) inlines one of
the calls in the original (its inlined copy has `DW_AT_const_value K`) and keeps the others as separate tail calls
(`mov r0, r4; mov r1, #K` repeated before a shared `add sp; pop; b`); ours makes one call with a selected argument
(`it eq; moveq r1, #...`), not inlined, and is tens of bytes shorter (`CTaskComplexSunbathe::CreateFirstSubTask`:
364 against 428).

**Cause:** the module-level SimplifyCFG (after `instcombine`, before the inliner) sinks the calls that end the
return block's unconditional predecessors into one call with a phi argument, and the inliner then sees a variable
argument. `SinkThenElseCodeToEnd` (`build/clang-r15c-src/llvm/lib/Transforms/Utils/SimplifyCFG.cpp`) allows at most
one *conditional* predecessor; a lone `return NULL;` is an empty block that's folded into the return block's phi,
making its predecessor that one conditional predecessor, so the sinking goes ahead.

**Try:** give the return block a second conditional predecessor: a second `return NULL;` (or another return of an
existing value) from another branch, even one a later pass proves dead. With two, nothing is sunk, the constant call
is inlined and the others stay as calls, as in the original. Check `-mllvm -print-after-all` on the debug compiler:
the call count drops at the "Simplify the CFG" right after "Combine redundant instructions" when it sinks. Where
the original's second return is isn't always clear (`CreateFirstSubTask`'s line table puts the `NULL` test four tabs
deep; cleanup #1008).
