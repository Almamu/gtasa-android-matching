**Symptom:** a model index compared with constants is loaded `ldrh` in the original and `ldrsh.w` in ours (or the
other way round), with the same compares after it.

**Try:** read `m_nModelIndex` directly instead of `GetModelIndex()` (which returns `uint32` and sign-extends), or the
reverse; the DWARF's inlined-call list says which: `CHeli::BlowUpCar` inlines `GetModelIndex` twice for four model
tests, and its other two read the member.
