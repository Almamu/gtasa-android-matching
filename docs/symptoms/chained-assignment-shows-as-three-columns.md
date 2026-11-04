# Three zero stores in the other order: a chained assignment

Family: 4.3

**Symptom:** on arm64 a pair of zero stores comes out in the other order (`stur xzr, [x19, #0x34]` before
`str wzr, [x19, #0x30]`), armv7 matches. The line table has one line with columns 16 apart, one per `=`.

**Try:** `a.x = a.y = a.z = 0.0f;`: the rightmost is stored first. `WaterCreature_c::Init`, `m_offsetPos`.
