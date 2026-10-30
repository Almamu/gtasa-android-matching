# A bitfield set from a comparison selects between masked words in the original

Family: 4.8

**Symptom:** the original sets a one-bit field from a comparison by selecting between the old byte with the bit
cleared and with it set (`bic`/`orr` of the loaded byte, then a conditional move); ours computes the bit with
`moveq #1` and `orr`s it in.

**Try:** `if (a == b) m_bFlag = true; else m_bFlag = false;` instead of `m_bFlag = (a == b);` or a `?:`
(`CTaskComplexDragPedFromCar::CreateFirstSubTask`, TaskCar.cpp).
