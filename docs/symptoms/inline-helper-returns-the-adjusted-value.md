# An inline range helper returns the adjusted value, not the offset

Family: 4.4

**Symptom:** an inlined chain of range tests (`if (bankId > 689) ...; if (bankId > 637) ...`) loads one constant per
case into a register and adds it after a shared tail (`mvn r4, #0x1ac; b`, then `add r0, r4`), but its last case
computes the result directly and skips the add (`cmp r0, #6; it gt; subgt r0, #7; b`); ours materialises every
case's constant, the last one with a select (`movs r3, #0; cmp r0, #6; it gt; mvngt r3, #6`), and adds it once.

**Try:** have the helper return the adjusted value (`return bankId - 690;` ... `return bankId;`) and drop the add at
the call site, instead of returning an offset that the caller adds (`bankId + GetBankOffset()`). The per-case adds
are tail-merged back into one, and the last two cases fold into the select of `bankId - 7` and `bankId`.
`LoadTask::GetBankOffset`, inlined twice in `LoadTask::TryLoadSound` (`Code/Audio/AEMP3BankLoader.cpp`).
