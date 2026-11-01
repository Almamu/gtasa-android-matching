# An `&&` chain that is really two nested ifs

Family: 4.2

**Symptom:** the tests of one condition come out in another order than the source's `&&` chain (a bool local tested
between a pointer and its flag, the pointer's field load if-converted after it), and the line table has one of the
tests on a later line, one indentation deeper, with nothing else on the lines between.

**Try:** split the chain where the line table does: `CFireManager::Update` has `if (pEnt && pEnt->m_nFlags.b...)` on
line 252 (columns 8, 13, 16, 31) and `if (bGroundFound && Coors.z > 0.5f)` on 254 (column 9: four tabs and `if (`),
which gave the original's test order (and its size, after the other changes to the function had made ours 8 bytes shorter).
