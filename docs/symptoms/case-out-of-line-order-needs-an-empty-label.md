# A case only matches written out of the line table's order

Family: 4.1

**Symptom:** a switch matches (or is the same code with its literal pool entries, or the order LICM hoists two
addresses in, swapped) only with one or two cases moved to where the line table says they aren't: the last case
written first or in the middle, a case pulled ahead of its neighbours. The host's `qsort` isn't the cause: none of
the eight family members tried (2026-10-30) changed with `experiments/host-qsort/msqsort.c` preloaded.

**Try:** put the cases back in the line table's order and add empty labels `case V: break;` where the line table
leaves free lines, rather than moving cases. Clang points such a case at the default's block, and the first
SimplifyCFG drops it with `SwitchInst::removeCase`, which moves the switch's *last* case into its slot (front to
back: a second label takes the case that is last by then). The case list's order is the successor order, which
sets instruction selection's reverse post-order (the order constants enter the pool) and LICM's hoisting order,
while the blocks stay in source order. `tools/emptycases.py` tries every placement of up to `-k` labels and checks
the bytes and the relocation order. Fixed this way: `CRunningScript::ProcessCommands300To399` (`case 336`, #460),
`CShadows::StoreShadowToBeRendered` (`case 0`, #568), `CMenuManager::ProcessMenuOptions` (two labels, #564),
`RpGeometry2dEffectStreamRead` (`case ET_SUNGLARE`, #242), `ProcessEvents` in `ANDMain.cpp` (CHAR and TOUCH,
#805). The values can't be recovered (any unhandled value matches); only placements in line-table gaps are
plausible. It doesn't help when the original's block order differs too (`CPhoneInfo::Update`, #233: no placement
of up to five labels matches).
