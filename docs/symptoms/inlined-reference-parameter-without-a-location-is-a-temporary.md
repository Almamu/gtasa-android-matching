# An inlined reference parameter with no location was passed a temporary

Family: 4.11

**Symptom:** an inline function taking a `const T &` (a `CVector2D`, a `CVector`) is inlined, and the original loads
the argument's members earlier than ours: both coordinates before a branch (at line 0, hoisted from both arms by
BranchFolding), where ours loads the second one only in the block that compares it. `tools/locals.py` lists the
inlined copy's parameter as `[abstract only]`: the original's concrete inlined DIE has no entry for it at all.

**Try:** pass a temporary copy (`IsInside(CVector2D(vecCoords.x, vecCoords.y))`, or `CVector2D(vecCoords)`, which gives
the same code and DWARF): SROA splits the copy into two loads at the call, and the parameter, which pointed at the
removed copy, loses its location. Passing the variable itself gives the parameter a register location (`DW_OP_reg1`)
in ours, so check with `llvm-dwarfdump --name=MANGLED --show-children` on both objects. `CWidget::CoordsAreInsideWidget`
(#275): the copy was a FAKEMATCH until this evidence; it matched with `CRect::IsInside` as an outside test
(`v.x < left || ...`, the columns of rect.h:136) and a `return` in each branch (the DWARF has no result local).
