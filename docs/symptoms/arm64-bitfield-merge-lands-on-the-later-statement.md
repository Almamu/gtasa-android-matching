# Bitfield writes to one word: the merged `and` sits on the later statement's line

Family: 4.8

**Symptom:** arm64 only: every instruction lines up but the registers of a few bitfield writes differ (the flags
word's load, the `and` mask and an `or`), and the original's line table puts the combined `and` and `or` of one flags
word on the *last* statement that writes that word (`CObject::ProcessControl`'s exploded-object block: the load at
698, the `and 0xff7ffffd` and `orr 0x800000` both at 702). Ours puts the `and` on the first statement.

**Why:** `x.bA = true;` is `(x & ~A) | A`, which the first InstCombine folds to `x | A` on its own line. A later
`x.bB = false;` (after GVN forwards the stored word) adds an `and ~B` *at the later line*, and InstCombine's
demanded-bits constant shrinking turns the pair into `and ~(A|B)` + `or A` (both visible in `-S -emit-llvm`). Written the other way round (`bB = false` first, `bA = true` last) the
`and` stays on the first line and the `or` on the last. The instruction order is the same, but the `and` is created
earlier, so its virtual register is numbered earlier and the greedy allocator breaks its ties differently.

**Fix:** write the statements in the order the line table shows: the `= true` store whose word load opens the block
first, the `= false` store that carries the combined `and` last. In `ProcessControl`: `bIgnoresExplosions = true;
bIsVisible = false; bUsesCollision = false; SetMoveSpeed(...); bDoGravity = false;`. The columns (`=` at 47, 31, 35,
39 with the statements at column 5) fit exactly the member paths with a 6-character prefix such as `this->`
(unconfirmed). Proving it first in the IR also works: a guessed non-constant right-hand side (`= !m_nFlags.bIsVisible`)
keeps the `and` alive until GVN and gives the same bytes.
