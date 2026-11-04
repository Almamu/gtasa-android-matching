# A two-field struct carried across a loop keeps one half as its own phi

Family: 4.9

**Symptom:** a loop that carries a small struct (`CNodeAddress`: two `UInt16`s) from one iteration to the next,
`CurrentNode = NewNode;` at the loop's end, comes out longer on armv7 with more spills: our loop header has two
phis (the whole value and `lshr value, 16`), the original one i32 phi with the `lshr` after the first test, on
line 0. arm64 matches either way.

**Mechanism:** the post-inline SROA splits the local into its fields' slices when anything reads a field directly
(`IsEmpty()`, `GetRegion()`, the constructor's `SetEmpty()`). InstCombine turns the first field's phi of `trunc`s
into an i32 phi, but the second field's phi of `lshr X, 16`s only folds (`FoldPHIArgOpIntoPHI`, which leaves the
new `lshr` with no line) when every incoming `lshr` has one use. The latch's is EarlyCSE's shared copy of the same
extract an inlined by-value call (`FindNodePointer(NewNode)`) made, so it has more. An IR edit to one phi plus the
header `lshr` matches the original (`CCarCtrl::GenerateCarCreationCoors2`, #819).

**Try:** look for source where the value flowing back into the loop is extracted only for the copy: the
FAKEMATCH form reloads `CurrentNode` from the array at the loop's top, which GVN's PRE turns into the phi (but
the line table doesn't have that load). Not solved yet.
