# A switch that picks a value into a local: the DWARF's `const` local says the value went straight into the struct

Family: 4.11

**Symptom:** a switch (often nested, per case and per index) sets a float, and ours keeps the value in a local
(`float TRANS_Y = 0.0f; switch ... TRANS_Y = LineHeight * k; ... trans.y = TRANS_Y;`). The code is the same size, but
in one case the original sets its default and first value before the range check and jump table (`vmov s9, s6;
cmp; bhi; vmov s9, s2; tbb`), where ours sets them in the case blocks. `tools/dwcmp.py --loclists` shows the local as a
constant in the original (`TRANS_Y: =0xbf000000(-0.5f)`, type `const float`) and as registers in ours, and the struct
(`trans`) with more location ranges in the original, including a `{x, =0, =0}` range right after its declaration.

**Try:** read the DWARF literally: the struct is initialised at its declaration (`RwV3d trans = {fRsWidth * -0.5f,
0.0f, 0.0f};`), the cases assign the member directly (`trans.y = LineHeight * 1.0f;`), and the `const` local is a
constant used in one case (`const float TRANS_Y = -0.5f; ... trans.y = LineHeight * TRANS_Y;`).
`CCustomRoadsignMgr::CreateRoadsignAtomicA` matched this way (sweep 11); its `CVector vtab[4]` with constant pieces in
the DWARF is an aggregate initialiser, and the colour loop the DWARF has no counter for is written out.
