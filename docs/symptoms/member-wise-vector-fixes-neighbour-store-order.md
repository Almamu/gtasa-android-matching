# Two float stores to a neighbouring vector swapped, fixed by setting the other vector member by member

Family: 4.3

**Symptom:** The function is the same size and everything matches except that two `vstr`s to one stack vector come
out swapped (ours `vstr s4, [sp, #0x28]; vstr s2, [sp, #0x24]`, the original stores `.x` then `.y`). Reordering the
statements that write that vector changes nothing or makes the function longer. Another vector in the same case is
built from a constructor (`CentreVec = CVector(a, b, c);`) and copied with `ldm`/`stm`.

**Try:** Write the *other* vector member by member (`CentreVec.x = a; CentreVec.y = b; CentreVec.z = c;`). Its
`ldm`/`stm` copy stays the same, but the stores to the rotation vector come out in the original's order. This fixed
case 2361 of `CRunningScript::ProcessCommands2300To2399` (`Control/script12.cpp`, #1198). Why the constructor's
temporary changes the store order of an unrelated vector is **unconfirmed** (probably the scheduler's memory chain
order around the inlined `CVector(float, float, float)`). To check, compare `-mllvm -print-after-all` for the two
forms.
