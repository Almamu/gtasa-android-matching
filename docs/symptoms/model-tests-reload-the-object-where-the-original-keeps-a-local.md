# Model tests reload the object where the original keeps one register

Family: 4.9

**Symptom:** a long function with model tests spread over many lines (`pObject->GetModelIndex() == MI_X`) is tens of
bytes longer and has more stack: ours reloads the object pointer and `ldrsh`es the index again after each call, the
original loads it once (`ldrsh.w r11, [r6, #0x26]`) and compares that register everywhere, with other values
spilled instead.

**Try:** look for a local the DWARF declares at the top of the block (`uint32 ModelIndex` at line 1100 in
`CPickup::Update`) and check which tests have an inlined `GetModelIndex` (`tools/locals.py`): the ones without it
use the local, `uint32 ModelIndex = pObject->GetModelIndex();`. The columns agree (`if (ModelIndex == MI_PICKUP_BRIBE)`
puts the global's load at column 23 at 4 tabs). In `CPickup::Update` that took 56 of the 64 extra bytes; the tests
that do have the inline (`GetModelIndex()` at 1528/1556/1618) stay calls on the object.
