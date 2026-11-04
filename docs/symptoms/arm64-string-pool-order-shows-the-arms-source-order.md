# arm64 string pool order shows the arms' source order

Family: 4.10

**Symptom:** every function of a unit matches and it doesn't link: `.text` differs by the two `add` offsets of two
strings, `.rodata` by those strings' places. armv7 shows nothing: its strings go out in the literal pools' order, which
follows the code's layout. `CMenuManager::SwapTexturesRound`: `"MODELS/FRONTEN2.TXD"` before `"MODELS/FRONTEN3.TXD"`,
while the code laid out first loads FRONTEN3.

**Try:** clang creates a function's strings in source order, so the strings give the order of an `if`'s arms; the block
layout doesn't, as it follows the branch weights. The lines agree (the FRONTEN3 arm is at 524-557, the other at
481-522). Swap the arms and negate the test, which gives the same code: `if (!loadMap && FindTxdSlot("frontend3"))`
(477:15 the `&&`, :18 the call).
