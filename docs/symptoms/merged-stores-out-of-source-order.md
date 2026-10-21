**Symptom:** a constructor that zeroes members differs only in the order of its merged stores (`vst1`/`strd` blocks,
or a byte store and a word store); permuting the zeroed members (`tools/permuter.py`) never helps, and the line table
puts the bitfield clears or the byte member after the others.

**Try:** move the bitfield or byte assignments to the top (`CCollisionData::CCollisionData`: the three flags first;
`CColModel::CColModel`: `m_level` before `m_pColData`). The lines of merged stores aren't the source order.
