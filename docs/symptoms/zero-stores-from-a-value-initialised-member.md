# Zero stores from a value-initialised member

Family: 4.3

**Symptom:** a constructor zeroes a stretch of members the source never sets there (two `vst1.32` of a zeroed `q`
register across a `CVector2D` and the 20 bytes after it), and the line table puts the stores on the neighbour's
constructor; the members are overwritten later in the body anyway.

**Try:** value-initialise the member in the mem-initializer list (`m_acquaintances()`), with its class's default
constructor defaulted (`= default`) rather than user-provided (`{}`), so value-initialisation zeroes it. LLVM merges
the zeroing with the neighbour's stores. `CPed::CPed` matched its first 0x9a bytes this way (`CAcquaintance`).
Members the line table puts before the base and member-object constructors' stores (`m_nHealth`, `m_nMaxHealth`,
`m_nArmour`, `m_nPedType` at lines 208-211, stored in member order) are in the mem-initializer list too.
