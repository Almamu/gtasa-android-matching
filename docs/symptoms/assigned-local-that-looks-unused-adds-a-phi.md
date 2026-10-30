# A local that looks unused but was assigned

Family: 4.6

**Symptom:** A float add has its operands swapped in one place only (`vadd s0, s22, s0` where the original has
`vadd s0, s0, s22`), and one operand is a phi (an offset set in two branches). Its twin a line earlier
(`fCenterX + fSizex * 0.5f + fOffsetx`) matches. Reordering the declarations fixes it, but only in orders the
DWARF's declaration lines rule out.

**Try:** Look for a local the source seems not to use that the DWARF gives a location list, often in the register
of a variable it copies. `fSizey` in `CHud::DrawCrossHairs` lives in `fSizex`'s register, because the original sets
`fSizey = fSizex;` in both branches and draws with it (y positions and heights). Its extra phi in the merge block
shifts Reassociate's ranks (phis rank in block order). After the copies merge, the add keeps its source order.
(Reassociate ranks: see the operand-order rows above.)
