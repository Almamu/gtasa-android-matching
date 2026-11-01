# A bool given another bool's value before an `if` that sets it true

Family: 4.8

**Symptom:** a later `if (bFlag)` block of the original is reached from several paths and tests a second bool
(`cmp rX, #1`) in one shared block, where the draft has a separate `cbnz`/`cmp` block per path (one more block, a few
bytes more), and the draft's `|| other` term carries the condition's own line where the original's branch carries the
line of the later `if (bFlag)`. The flag's DWARF location list helps: the original's is `const 0` then `const 1`
from the assignment on, the draft's has no location.

**Try:** on those paths the original assigns the value instead of branching on it: `bFlag = sameGang; if (a && b)
bFlag = true;` rather than `if ((a && b) || sameGang) bFlag = true;`, and `else { bFlag = sameGang; }` rather than
`else if (sameGang) bFlag = true;`. JumpThreading duplicates the later `if (bFlag)` into each predecessor where the
flag is a constant, and the paths where it is `sameGang` keep the original block, shared.
`CEventHandler::ComputePedCollisionWithPlayerResponse` (follow-leader case and the final `else`): the last 8 bytes.
