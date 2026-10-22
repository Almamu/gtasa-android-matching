**Symptom:** a constructor that zeroes members differs only in the order of its merged stores (`vst1`/`strd` blocks,
or a byte store and a word store); permuting the zeroed members (`tools/permuter.py`) never helps, and the line table
puts the bitfield clears or the byte member after the others.

**Try:** move the bitfield or byte assignments to the top (`CCollisionData::CCollisionData`: the three flags first;
`CColModel::CColModel`: `m_level` before `m_pColData`). The lines of merged stores aren't the source order.

A chained assignment stores right to left: `m_red = m_green = m_blue = 0.6f` stores `m_blue` first, then merges red and
green into one `strd`, which is what `Fx_c::AddBulletImpact` has; three separate assignments merged the other way.

The same in an inlined base constructor: `CTaskComplexPartner`'s `m_abortTask = false` had to come before
`m_state`/`m_firstToTarget` (line table: after them) for the derived `Clone`s that pass a constant `fineTune`, where
`m_abortTask` and `m_fineTune` merge into one `strh`; the out-of-line constructors matched either way.
