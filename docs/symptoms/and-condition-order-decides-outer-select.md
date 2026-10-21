**Symptom:** an `if (a && b) x = c;` that the compiler turns into selects nests them the other way round from the
original (`it le`/`it gt` swapped, `orrs` of the negated flags where the original has `ands` and `cmp #1`).

**Try:** swap the two tests: the select on the first test ends up outermost. `CPlane::VehicleDamage` only matched with
`if (m_nHealth <= 0.0f && fOldHealth > 0.0f)` and `(m_nHealth <= 1.0f && fOldHealth > 0.0f)` in the blow-up test,
not with the old health tested first.
