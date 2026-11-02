# Two pairs of locals in swapped stack slots: the names have swapped roles

Family: 4.9

**Symptom:** two pairs of address-taken locals (`CVector`s passed to `RwV3dTransformVectors`) only match when
declared in the opposite order from the DWARF's declaration lines: with the DWARF's order, the pairs swap stack slots.

**Try:** read which slot the DWARF gives each local (its location list, `llvm-dwarfdump --name=...`) and which slot
each inlined constructor (by its call line, `tools/locals.py`) stores its constants to: the names may play the other
role. In `CPed::GetHeadAndFootPositions` (#706) `vecOffsetHead` is the zeroed output that is added to the head
position and `tempVectorHead` holds the constant (0.5, 0, 0.2); declared in the DWARF's order with those roles, the
code and every location match. `tools/dwcmp.py --frame` flags it as the same locals at other offsets.
