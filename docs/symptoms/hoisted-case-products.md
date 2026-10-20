**Symptom:** the original multiplies by a small table promoted into the literal pool (`adr`, then `vldr`/`vmul`
under a range check) inside a loop, where ours hoists one product per switch case out of the loop.

**Try:** the original's table is a switch table clang built after sinking the cases' common multiply. Ours doesn't
sink it, whatever the shape of the cases, so no table appears. A `static const` array gives the same code, but it
leaves a symbol the original doesn't have. An asm label starting with `.L` keeps it out of `.symtab`; mark it
FAKEMATCH (`CCustomRoadsignMgr::CreateRoadsignAtomicA`, #362).
