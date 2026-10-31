# Calls at line 0 after one branch's calls: the other branch makes them too

Family: 4.4

**Symptom:** the original is longer by a call or two. In the original's line table one branch's calls run on their
own lines and then one more call (and what follows it) sits at line 0, reached by a `b` from another branch; in ours
that call is on its own line, only in the first branch.

**Try:** a line-0 call is code that branch folding merged from two branches (the merged copy loses its line), so
the other branch makes the same call before the join. Add it there. `CWeapon::DoWeaponEffect` (#196): the
`m_pWeaponFxSys != NULL` branch also calls `SetConstTime(true, 1.0f)` after `SetMatrix`, which the draft lacked; the
original's `SetConstTime` and `RwMatrixDestroy` are one shared tail at line 0. Check the count of code lines in each
branch against the source too (the original had three call lines in the first branch, the draft four).
