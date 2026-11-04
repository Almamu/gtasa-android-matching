# arm64: a pointer and a counter that LSR merges into one register

Family: 4.11

**Symptom:** arm64 only: our loop keeps two induction variables (one stepping by `1 << 32` for a sign-extended `int`)
where the original has one 64-bit index, `sxtw` where the count is passed on, and is shorter. In the arm64 DWARF the
counter is `const 0` (its initialiser) and a pointer local has no location at all; armv7's DWARF still gives the
counter a register.

**Try:** declare both, as the DWARF does: a pointer advanced with `*efinish++` and an `int len` counted with its own
`len++`, and reset both after use (`estart = efinish; len = 0;`). LSR rewrites both into one index, which is why
neither keeps a location on arm64. `logExtensionsStrings` (`nv_syscaps.cpp`, OSWrapperInt, #1759).
