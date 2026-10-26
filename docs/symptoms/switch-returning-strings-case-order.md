**Symptom:** a large `switch` that returns a string literal per case (an enum-to-name function) matches in shape but
the code or the merged `.rodata.str1.1` differs, because the case bodies and strings come out in another order.

**Try:** order the cases as the original's strings are ordered in the unit's piece (the order of first use), not by
value. `EnumString` in `gl2toes2/ImplDebugging.cpp` (495 cases) follows OpenGL's `gl.h` definition order. The values
and strings can be recovered by emulating the original's compare tree and `tbh` tables for every input (a small
capstone-based interpreter; see the journal of 2026-10-30). Short strings the original keeps in the function's
constant pool (`adr`, LLVM's constant promotion) need nothing special: ours are promoted the same way.
