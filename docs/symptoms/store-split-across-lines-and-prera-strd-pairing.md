# A field's store far from its neighbour keeps it out of a pre-RA `strd`

Family: 4.3

**Symptom:** a run of stores to one global (constructors inlined into a static initializer) matches except for one
store's slot, and every order the line table seems to allow misses armv7. Moving that store earlier in the IR pairs
it with the next field (another constructor's store) into an `strd`, and the function is 4 bytes short.

**Why:** the DAG scheduler emits the run in the reverse of its final TokenFactor (the unchaining rule), and then
ARM's pre-RA load/store optimizer (`ARMPreAllocLoadStoreOpt::RescheduleOps`) moves each run of consecutive same-size
stores to its last store's position, pairing two of them into an `strd` only when they're at most `NumMove * 4`
instructions apart. So the store has to come late enough to stay unpaired and early enough to stay before the
others. `-mllvm -print-before=arm-prera-ldst-opt -mllvm -filter-print-funcs=...` shows the scheduler's order.

**Try:** a cheap IR search: cut the function out (`tools/irfunc.py`), permute only the stores with constraints taken
from the line table's visible rows (line, column order), and compile with `-Xclang -disable-llvm-passes` (72 orders
take 2 s). Don't assume stores that a merged `strd`/`strh` hides share their partner's line.
`CAEScriptAudioEntity`'s constructor (#442): `m_bInACrane = false` comes after `m_pCrane = NULL`, not with
`m_bMiniGameOneShotTriggered` (the `strh` of the two flags takes the lower one's row, 66:38); 14 orders match armv7,
8 of them arm64 too.
