**Symptom:** same frame size, but two stack locals sit 4 bytes apart from the original's (ours `add r1, sp, #0xc`,
the original `add r1, sp, #8`): the original's local starts on an 8-byte boundary, leaving the 4 spare bytes at the
top of the frame instead of the bottom.

**Try:** initialise the local as an aggregate (`RwV3d vec = {0.0f, 0.0f, 0.0f};`) rather than member by member.
The aggregate zeroing is lowered as a memset, and SelectionDAG raises the stack object's alignment to 8 so it can
use `strd` (`PreInstanceClump` in `Clothes/ClothesBuilder.cpp`).
