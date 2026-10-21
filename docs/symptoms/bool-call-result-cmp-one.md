**Symptom:** the test of a `bool` function's result is `cmp r0, #1; bne` in ours and `cbz r0` in the original (the
same branch, the code after it shifted by two bytes).

**Try:** store the result in a `bool` local and test the local (`bool bCanBeUsed = pObj->CanBeUsedToTakeCoverBehind();
if (bCanBeUsed)`). `CCover::Update`'s object loop. A `bool` parameter with the same symptom
(`CCover::FindAndReserveCoverPoint`'s `bForAttack`) didn't change this way, nor with `== true`, `!= false` or a copy.
