# Three copied fields come out in the wrong registers at an if/else merge: mem2reg can't give every phi order

Family: 4.9

**Symptom:** a value copied in both arms of an `if`/`else` and stored after it (a `CVector` assigned in each arm,
then its x, y and z stored) gets the right instructions but other registers: `ldm`/`stm` where the original has
`ldrd`/`ldr` and `strd`/`str` (x, y in r1, r2 and z in r0). IR surgery that only reorders the merge block's phis
fixes it, and only one order does (`CRunningScript::ProcessCommands1900To1999` case 1958, #96: z, x, y). A store
block with no line-table row at all in the original means the stores were written in both arms and sunk by
SimplifyCFG (`DILocation::getMergedLocation` gives no location to the merged copy); stores written once after the
`if` keep their lines.

**Cause:** the phis of one alloca's slices come from mem2reg, which inserts each phi at the front of the block in
the order it processes the slices. SROA pushes an alloca's slices in offset order (x, y, z), and mem2reg's
swap-remove walk (`docs/symptoms/mem2reg-phi-order.md`) can only turn a list holding x before y before z into the
processing orders x y z, z x y or z y x, whatever quick-path or other allocas surround them (checked by brute force
over every list of up to 10 entries): phis z y x, y x z or x y z, never z x y, x z y or y z x. A missing order needs
one phi made by something else, later: SimplifyCFG sinking two stores into the merge block (its `.sink` phi goes in
front too), InstCombine merging the two stores (`storemerge`), or GVN.

**Try:** compare the IR orders that match (IR surgery on the phis) with the three mem2reg can give. If the wanted
one isn't among them, look for a source shape where one field's stores stay apart in the arms until after the SROA
that runs after inlining (then sink later) while the others are sunk at once. #96's case 1958 matches with the z
stores written first in each arm and the else arm's `TempCoors.x`/`.y` assignments between its z store and its x/y
stores, which is a FAKEMATCH (#970): the original's real shape is still unknown.
