# A bitfield flag copied through a select

Family: 4.8

**Symptom:** Copying one bitfield flag into another bitfield compiles in the original to a select of the two
results (`bic r0, r3, #1; tst r5, #8; it ne; orrne r0, r3, #1; strb`). Ours is a bit move
(`lsrs r2, r2, #3; bfi r5, r2, #0, #1`).

**Try:** An `if`/`else` that stores `true` and `false`: `if (pObj->bOutOfStock) msg.bOutOfStock = true; else
msg.bOutOfStock = false;`. The line table gives it away: the statement's column is an `if (` condition column
(tabs + 5), not an assignment's `=` (`CPickups::DoPickUpEffects`, line 2303).
