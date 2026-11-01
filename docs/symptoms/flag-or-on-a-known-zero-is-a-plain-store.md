# An inlined flag setter stores a constant where every other copy loads and ORs

Family: 4.8

**Symptom:** an inlined `SetFlag(2)` (`m_flags |= flag`) whose whole range in the original is one `strb` of the
constant, right after a virtual call, where ours (and every other copy of the setter in the binary) loads the byte
and ORs it. The line table has a line with no code between the call's line and `SetFlag`'s.

**Try:** the byte was cleared just before: `ClearFlags(); SetFlag(2);`. GVN forwards the cleared 0 into the OR and
dead-store elimination drops the clear; an inlined call that leaves no instructions leaves no DWARF either, so only
the line gap shows it. `CStreaming::Init2`'s model loop (#137, `ms_aInfoForModel[i].ClearFlags()` at line 4178).
