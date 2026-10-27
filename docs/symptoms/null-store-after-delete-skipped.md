# The NULL store after a delete is skipped when the pointer was already NULL

**Symptom:** the original's null test before a virtual `delete` (`cbz r0`) jumps over both the destructor call and
the following `p = NULL` store; ours tests the pointer, calls the destructor, then stores NULL on both paths (or
keeps the pointer's base address in a register across the call instead of reloading it from the GOT).

**Try:** put the store inside the null test: `if (p) { delete p; p = NULL; }`, not `delete p; p = NULL;`. In
`CHID::CheckForInputChange` (`src/Code/FrontEnd/HID.cpp`) all seven delete sites needed it, and the line table puts
each pair on one source line, so the original probably used a `SAFE_DELETE`-style macro (**unconfirmed**: the DWARF
has no macros).
