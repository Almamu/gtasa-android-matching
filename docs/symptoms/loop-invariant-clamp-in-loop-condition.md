# A clamp computed at the loop's start instead of before it

Family: 4.5

**Symptom:** the original computes a clamp of a parameter (`cmp r2, #4; it ge; movge r2, #4`) in the loop's
preheader, after the loads that set up the loop; ours computes it at the top of the function, a few instructions
earlier, and the registers differ.

**Try:** write the clamp in the loop's condition instead of as a statement before the loop (`if (C < MIN(MaxNumStored,
4) && ...)`): LICM hoists it into the preheader. `CGarage::StoreAndRemoveCarsForThisHideOut` and
`...ImpoundingGarage` matched this way.
