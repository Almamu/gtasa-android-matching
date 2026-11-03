# A for loop's increment block reattaches the backedges late

Family: 4.5

**Symptom:** A list walk written `pList = head; while ((pList = pList->pNext) != NULL)` has the original's size or
is off by 20 bytes or so. The IR is the same apart from the order of its blocks: LoopSimplify puts the loop's backedge
block after the wrong test. One test that skips the rest of the body then comes out with the other polarity (a
`teq`/`bne` becomes `eor` + `lsls #31`, because SelectionDAG inverts a branch whose true successor is the next block),
and the registers change. The skipping edges are made at different times: the first SimplifyCFG, InstCombine swapping
a branch, or the second SimplifyCFG once SROA has removed a block-scoped local's `lifetime.end`. Which test's edge ends
up oldest depends on that timing, and no spelling of the tests changes it. Two more signs: the original's `pNext` loads
(the one before the loop and the one at each latch) are on line 0, where ours carry the loop line, and the list
pointer's location list has another shape (`r10+0 r1` against `r10/r1`).

**Try:** A `for (pList = head->pNext; pList != NULL; pList = pList->pNext)`. Every path through the body falls into
`for.inc`. That block isn't empty until mem2reg (it holds the pointer's load and store), so the second SimplifyCFG folds
it into `for.cond` and reattaches all the backedges in one go, in `for.inc`'s use-list order. The pNext loads also end
up on line 0. `CAnimManager::BlendAnimation(RpClump *, AssocGroupId, AnimationId, float)` (#1189) needed this, plus
nested ifs for the facial test (`if (isFacial) { if (!pAnim->IsFlagSet(ASSOC_FACIAL)) blendOut = FALSE; } else {
if (pAnim->IsFlagSet(ASSOC_FACIAL)) blendOut = FALSE; }`). Those give the original's `!isFacial ^ facial bit`;
`!=`, `== !` and `^` give `isFacial ^ facial bit` with the branch flipped. Its sibling overload uses the `while` and
matches, so check each function's loop on its own. To find the timing, print `; preds =` of the loop header after each
pass (`tools/cc-debug.sh ... -mllvm -print-after-all -mllvm -filter-print-funcs=...`).
