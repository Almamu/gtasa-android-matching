# A return value set in the entry block shows a non-short-circuit `|`

Family: 4.2

**Symptom:** a function with many `return -1;` exits materialises the `-1` once in the entry block (arm64: `mov w24,
#0xffff` before the first `cbz`), and its first two tests both branch straight to the return; ours sets the `-1` after
the first test and sends the first exit through a block that sets it. The original's line table puts both tests (and
a speculated third) at the `if`'s column.

**Try:** `if (!pEntityAttachedTo | !b_Initialised)` instead of `||`. Both tests are then in the IR entry block, so
SelectionDAG emits the phi's `-1` once there and both split branches share it; with `||` the second test is its own
IR block with its own copy, which MachineSink moves into the edge. `CAEPedlessSpeechAudioEntity::AddSayEvent` (both
builds; the original's spelling is unconfirmed). Found with an IR dump of where `MOVi32imm` lands after Machine code
sinking.
