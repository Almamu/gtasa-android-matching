# Calls differing in two arguments stay separate (and get inlined)

Family: 4.4

**Symptom:** a function picks one of three `CreateSubTask(TYPE, ...)` calls; the original inlines all three (each
with its constant type folded into the callee's switch), ours keeps one out-of-line call with a phi'd type argument
(`NOT Inlining: cost=415` with `i32 %.sink` in `-debug-only=inline`). The DWARF lists three inlined copies, and the
callee's `pPed` parameter is `[abstract only]` in two of them.

**Try:** SimplifyCFG's `SinkThenElseCodeToEnd` (the pre-inliner run, after SROA) merges the calls when the join has at
most one conditional arc and sinking needs at most one phi per instruction. Pass the arguments the original passed:
there, two of the calls passed `NULL` for `pPed` (as the unit's `CreateNextSubTask` does), so two operands differ, the
sink isn't profitable, and each call is inlined with its constant (`CTaskComplexDestroyCar::CreateFirstSubTask`).
