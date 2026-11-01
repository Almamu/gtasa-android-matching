# A bitfield set from a comparison selects between masked words in the original

Family: 4.8

**Symptom:** the original sets a one-bit field from a comparison by selecting between the old byte with the bit
cleared and with it set (`bic`/`orr` of the loaded byte, then a conditional move); ours computes the bit with
`moveq #1` and `orr`s it in.

**Try:** `if (a == b) m_bFlag = true; else m_bFlag = false;` instead of `m_bFlag = (a == b);` or a `?:`
(`CTaskComplexDragPedFromCar::CreateFirstSubTask`, TaskCar.cpp).

Also for a signed one-bit field next to a 15-bit one stored in the same statement run (`Int16 NextInList : 15;
Int16 bDontStream : 1;`): `if (Flags) bDontStream = true; else bDontStream = false;` gives the original's
`bfc r3, #15, #17; it ne; orrne r3, r3, #0x8000`, where `Flags ? true : false` gives `movne r1, #1; orr.w r1, r4,
r1, lsl #15` (`COcclusion::AddOne`).
