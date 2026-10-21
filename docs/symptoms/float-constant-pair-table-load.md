**Symptom:** the original picks one of two float constants with `adr rN, <pool>`, `addne rN, #4`, `vldr`: a load from
a two-entry table in the literal pool, indexed by a flag.

**Try:** a ternary between the two constants (`fxMults.m_alpha = bInWater ? 0.2f : 0.15f;`): the backend turns a select
of two FP constants into that load (`Fx_c::AddWheelSpray`). Where the value is used next matters too: there the
`m_alpha += m_alpha * ratio` had to follow the ternary directly to get the operand order.
