# A loop's store order decides which store sinks into the shared tail

Family: 4.5

**Symptom:** after a loop that LICM promotes (its stores written once at the exit), the original jumps from the
loop's exit to a store shared with the `else` arm (`str w9, [x19, #0x104]` with line 0, reached by `b`), where ours
stores both members in the exit block and lays the blocks out differently (a long run of blocks moved).

**Try:** the order of the loop body's stores: the promoted stores come out in that order, and only the last one can
be sunk into a tail shared with the other arm's store to the same member. `CPlayerInfo::Process`'s taxi fare loop
matched with `Score++; TaxiTimer += 1000;` (and the loop on `Difference`, `Difference -= 1000`, which gives the
original's trip count without a `csel`), where the draft had `TaxiTimer += 1000; Score++;`.
