**Symptom:** a conditional call at the end of a branch is a branch around a `bl` in ours (`beq; bl`), but
predicated in the original (`it ne; blxne`), with the same size.

**Try:** invert the enclosing `if`/`else`: `if (m_Strength <= 1.0f) Extinguish(); else { ...; Create...(); }`
instead of `if (m_Strength > 1.0f) { ... } else Extinguish();` (`CFire::ProcessFire`). The block order changes the
branch weights the if-converter sees.
