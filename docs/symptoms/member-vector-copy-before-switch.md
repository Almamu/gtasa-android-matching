**Symptom:** a member vector's components are loaded once before a `switch` and kept in callee-saved registers
across calls in several cases (`ldrd r8, r10, [r5, #4]; ldr r11, [r5, #12]`); ours reloads the member in each case
after every call.

**Try:** copy it into a local at the top (`CVector Temp = p->m_vecPos;`) and pass the local where the original's
calls take the registers; uses that reload from memory stay on the member (`CExplosion::Update`). The DWARF lists the
local (here `Temp`), unused-looking.
