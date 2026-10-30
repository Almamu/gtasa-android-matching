# Byte loaded with ldrsb where the original has ldrb then sxtb

Family: 4.7

**Symptom:** a signed byte local read from a byte field is tested `> 0` and then decremented into the field: the
original loads it with `ldrb`, sign-extends a copy (`sxtb`) for the test and decrements the unextended value
(`adds #0xff`); ours loads it with `ldrsb` (and adds a `uxtb` before the decrement).

**Try:** move the read after the neighbouring store: `SetAudioHardwareAware(TRUE); nFrameDelay = GetFrameDelay();`
instead of the other order, with the decrement as `SetFrameDelay(nFrameDelay - 1)` (`CAESoundManager::Service`;
the line table's column for the subtraction showed the `- 1` inside the call).
