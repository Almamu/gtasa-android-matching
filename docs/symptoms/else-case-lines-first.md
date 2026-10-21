**Symptom:** an `if (count) { copy } else { free }` matches in size, but the free path is scheduled differently, and
the original's line table puts the zero case's lines before the copy's.

**Try:** invert the condition so the zero case comes first: `if (cCol.m_nNoOfSpheres == 0) { ... } else { ... }`
(`CCollisionData::Copy`, every array).
