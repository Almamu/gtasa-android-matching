# An unused local's initialiser still moves registers

Family: 4.9

**Symptom:** a big loop body is near the original's size but registers and spill slots differ throughout, and the
original computes an address (a `GetPosition()` fallback, `&m_vecMoveSpeed`) early that ours computes later or
spills. The DWARF lists a local with no location on a line whose only rows are those address computations, and an
inlined call there (`GetPosition`) with nothing else.

**Try:** give the unused local its initialiser: the value is dead, but its address arithmetic is CSE'd with the
later uses and keeps them in registers. `CProjectileInfo::Update` (`ProjectileInfo.cpp` line 819):
`CVector vecTestPos = pProj->GetPosition() + pProj->m_vecMoveSpeed;` (the column, 56, is `m_vecMoveSpeed`'s) took
the alignment from 0.54 to 0.79; the remaining differences were logic slips.
