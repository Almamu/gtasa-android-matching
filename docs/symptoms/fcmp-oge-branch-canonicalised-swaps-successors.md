# A `>=` float test's branch gets its successors swapped

Family: 4.2

**Symptom:** same size, same instructions, but the blocks after a float test are laid out the other way round:
the original falls through into the `else` path (or the no-change path's phi copy) and puts the `then` block
after something else, ours falls through into the `then` block. `-debug-only=block-placement` shows a 50/50 tie
won by the first successor. Every spelling at the call site (`if (!f())`, `== false`, an empty `then` and an
`else`) gives the same code. The same test can also move MachineLICM's hoisted GOT addresses in a loop elsewhere
in the file. **Cause:** InstCombine canonicalises a branch on a one-use `fcmp oge`, `ole` or `one` to the inverse
predicate (`ult`, `ugt`, `ueq`) with the successors swapped. A test that is a `uge` from the start (`!(x < r)`)
isn't touched, so its successors keep clang's order.

**Try:** spell the helper the test comes from as the original's line table suggests. In occlusion.cpp
`IsPointInsideLine` was `return ... >= Radius;`; the arm64 build's out-of-line copy has its body on 443 and its
closing brace on 446, with no rows for 444 and 445, so it is `if (... < Radius) return false; return true;`
(the phi of two constants becomes `xor (fcmp olt), true`, i.e. `fcmp uge`). That matched
`COccluder::ProcessLineSegment` (the swap after `IsPointInsideLine` now laid out after the shared `return true`
block) and `CEntity::IsEntityOccluded` (MachineLICM's order for `aActiveOccluders` and `TheCamera`) at once, #1223.
