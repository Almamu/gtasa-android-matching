# Value retested after a constructor call

Family: 4.2

**Symptom:** the original tests `v != 0 && cond` as `cmp; ittt ne; ...; cmpne; bne else`, then after the
then-branch's call that takes `v` (`new CCopPed(copType)`) tests `v` again (`cbnz r4`) before a call shared with
the else-branch. Ours has `cbz` and a plain compare chain, and no second test.

**Try:** the then-branch handles `v == 0` too: `if (v == 0 || cond) { p = new X(v); if (v == 0) p->F(); } else
{ p = new X(0); p->F(); }` (`CRoadBlocks::GenerateRoadBlockPedsForCar`, the pistol for a normal cop).
