# A non-void function without a return has no code and moves its neighbour

Family: 4.10

**Symptom:** `make` differs by a few bytes in `.text`, `.dynsym` and `.symtab` where an empty function should be:
the next function sits where the original has a 2-byte `bx lr`, so the two empty functions after it swap places
(`CPopulation::AddExistingPedInCar` then `DealWithZoneChange`). funcdiff counts the function as matching or missing,
since ours is 0 bytes.

**Try:** a non-void function whose body falls off the end is `unreachable` to clang and gets no instructions. Give it
the return the original's `bx lr` stands for: its line row (here line 3102, column 2, a statement at one tab, not the
closing brace) and the registers it leaves alone say what it returns (`return pPed;`).
