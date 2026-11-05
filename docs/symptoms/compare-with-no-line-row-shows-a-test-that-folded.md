# A compare with no line row of its own: a test before it folded after inlining

Family: 4.11

**Symptom:** the original's `cmp`/`b.cc` of an `if` inside a scope with locals has its own row, the condition's first
column, and ours has none (it stays on the inlined call's last row; in the IR, the `br i1` has no `!dbg`). Everything
else aligns, except perhaps a register tie in the greedy queue. `tools/lines.py --cols` shows it. A `return` in the
`if` goes through the scope's cleanups, so before inlining the cleanup block is a two-entry phi on two empty blocks:
the module-level SimplifyCFG's `FoldTwoEntryPHINode` deletes the `if`'s branch and the cleanup's own, with no
location, takes over.

**Try:** a test on the left of the `&&` that stops the fold and goes away after inlining: the `if`'s else block then
has two predecessors, so the `if`'s branch stays and carries the whole condition's first column.
`CGangs::ChooseGangPedModel` (#1879): `if (MI >= 0 && CStreaming::HasModelLoaded(MI))`, always true as `MI` is a
`uint16` once `GetPedGroupPed` is inlined. The loop body ends one slot index later, which lengthens the zone pointer
to 624 against the group value's 608, and that ended an `x22`/`x23` tie. On the right of the `&&`, or as an `if (MI <
0) continue;` of its own, the test leaves ours as it was. The binary doesn't say which test it was: `MI != -1` or a
call in the arm that inlines to nothing give the same bytes.
