# A CVector the DWARF lists without a location still needs its own stack slot

Family: 4.9

**Symptom:** a big handler's frame is 8 bytes smaller than the original's and nearly every case differs only in stack
offsets (`[sp, #0xa4]` against `[sp, #0xac]`, `add r0, sp, #0x30` against `#0x38`). One case fills a vector in memory
(a `GetBonePosition(v, ...)` or a struct copy at `[sp, #0x20]`) that the original keeps apart from the function-scope
vector other cases use (`[sp, #0x2c]`, the one with `breg13` locations in the DWARF).

**Try:** use a different function-scope vector for that case: one the DWARF lists with no location at all (here
`TempCoors`, next to the located `TempVec`). Function-scope locals live for the whole function, so two of them never
share a slot, while one variable used in both cases does. `ProcessCommands2100To2199` case 2185 (#99): switching it
from `TempVec` to `TempCoors` took the handler from 3 to 102 aligned cases.
