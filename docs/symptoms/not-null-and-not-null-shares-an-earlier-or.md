# `!a && !b` reuses an earlier `a || b`

Family: 4.2

**Symptom:** a later `if (!pTargetVehicle && !pTargetPed)` compiles to `cbz r5` on a bool ours computed for an
earlier `if (pTargetVehicle || pTargetPed || ...)` (`orrs.w r5, r1, sl; it ne; movne r5, #1`), where the original
repeats the test both times as `cmp r0, #0; it eq; cmpeq.w sl, #0` (`CTaskSimplePlayerOnFoot::ProcessPlayerWeapon`,
lines 634 and 664).

**Try:** `a == NULL && b == NULL` (the columns put its `&&` at 34, which fits that spelling). In a condition clang
turns `!p` into `icmp ne` with the branch targets swapped, so `!a && !b` folds to the same `or i1` as `a || b` and
GVN shares it; `== NULL` gives `and i1 (icmp eq), (icmp eq)`, which stays separate, and instruction selection emits
two null tests as one `cmp`/`cmpeq` (`ShouldEmitAsBranches`).
