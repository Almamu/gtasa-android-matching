# A bool call's test is `cmp r0, #1; bne` where the original has `cbz r0`

Family: 4.2

**Symptom:** a test of a `bool` returned by a call (`if (!b || IsRoom(...)) { body } else { ... }`) compiles to
`cmp r0, #1; bne else` in ours and to `cbz r0, else` in the original, with everything else equal (same size, the
same arm64 code). Most likely the IR's block order (unconfirmed: compare the two forms' `-emit-llvm` output): with
the body block first, the body is the fall-through and the branch is inverted on the way, ending as a compare with
1; with the fail block first in the function's block list (as in the FAKEMATCH form's IR), it's a plain test with 0.

**Try:** put the fail path's block first in source order (write the test the other way round, `if (b && !IsRoom(...))
{ fail } else { body }`). `CCarEnterExit::GetNearestCarPassengerDoor`'s bike back-right door (#1285): its natural
test with else branches gave all 1008 bytes but this one compare, and arm64 matched both ways (that function keeps the
inverted test as part of its FAKEMATCH, since its else branches aren't confirmed either).
