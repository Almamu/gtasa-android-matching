# A byte range test with a `uxtb` from InstCombine's early narrowing

Family: 4.7

**Symptom:** an `if (X == A || X == B)` on a byte field (`ldrb`) gives `subs; uxtb; cmp #1; bhi` where the original
has `subs; cmp #1; bhi`, all three rows at the `||`'s column and the `ldrb`'s at the start of `X` (not at the
member's column). arm64 can't tell the two apart (its DAG drops the mask), so it matches either way. A `switch` or
`X - Au <= 1` keeps the test on 32 bits but puts the rows elsewhere (the keyword, the `-`), and the line table can
show that the first compare's right-hand side is much longer than a literal.

**Try:** compare with something that is a constant only after inlining and has a narrow type: an inline function
(external linkage, not `static`) returning `Int8`/`Int16`/`UInt16` (`X == FirstGroup() || X == SecondGroup()`).
The first InstCombine (the module pipeline's, before the inliner) narrows `icmp eq (zext i8 X), 15` to i8
(`foldICmpWithCastAndCast`, InstCombineCompares.cpp), and the SimplifyCFG right after it merges the chain on i8.
`icmp eq (zext i8 X), (sext i8 call)` is neither narrowed (different casts) nor swapped (equal complexity); after
the inliner and EarlyCSE it is `icmp eq i32 X, 15`, which the post-inline SimplifyCFG merges on i32. An `int`
return puts the call on the left (SimplifyCFG only gathers constants on the right), and a `static` helper is folded
by IPSCCP before that InstCombine. A call that leaves no code leaves no DWARF, so the helper's name is a guess.
`CGroupEventHandler::ComputeResponseLeaderExitedCar` (#1422).
