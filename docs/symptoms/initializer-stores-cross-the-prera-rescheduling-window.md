# Initializer stores cross ARM's pre-RA rescheduling window

Family: 4.3

**Symptom:** a same-sized initializer has the wrong store order and an unwanted strd pairing two
adjacent fields. Reordering individual assignments often changes nothing.

**Try:** restore the source order using the line tables, then inspect the ARM pre-register-allocation
load/store pass. It sorts contiguous word stores into a group
only when the distance between the first and last stores is at most four times the number of stores.
It counts machine instructions, excluding debug values. Crossing that window can preserve the source
order without a barrier or an extra operation.

In `RpGeometryCreate`, the stores at offsets 16, 20, 24 and 28 have a limit of 16 instructions.
Restoring the initializer order puts them at positions 17, 19, 2 and 10: a span of 17. The pass leaves
them apart, and the later optimizer no longer pairs numMorphTargets and numTexCoordSets into a strd.
ARM64's different store pairing exposes source rows hidden by ARMv7's merged zero stores; use both
line tables before deciding that a store's source position is unconstrained.

There was a separate flag-calculation mismatch. Normalize public flags early and combine native bits
at the flags setter. InstCombine folds the two format masks together there, leaving the texture
selector early but keeping the mask local to initialization. Calculating the entire expression early
instead exports it across blocks; MachineSink then places its instructions at the block's start.

Neither correction needs volatile, assembly, an artificial helper, or a FAKEMATCH. The final source
matches all 29 functions of bageomet.o and the whole-library relink.
