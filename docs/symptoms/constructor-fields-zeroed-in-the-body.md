# Constructor fields zeroed in the body

Family: 4.3

**Symptom:** a constructor that zeroes a run of adjacent small members merges the stores differently from the original
(ours `strh [r4, #0xc]` + `strb [r4, #0xe]`, the original `strb [r4, #0xc]` + `strh [r4, #0xd]`, the halfword stored
late, after the vtable pointer).

**Try:** read the constructor's line table: init-list members get their own lines before the body's `{`, body
statements come after it. In `CTaskSimpleJetPack`'s constructor the five bools are in the init list, and
`m_nThrustStop = m_nThrustFwd = 0;` and the eight thrust and leg floats (one chained assignment, the column of its
first `=`) are in the body; moving them out of the init list matched the constructor and `Clone`, which inlines it.
