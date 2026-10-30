# Declaration order sets a loop's phi copies

Family: 4.9

**Symptom:** two `mov`s swapped in a block that feeds a loop's induction variables (`mov r1, r3; mov r2, r0` against
ours `mov r2, r0; mov r1, r3`, ahead of the scalar remainder of a vectorised loop in `skinmbr.cpp`'s
`openglSkinAllInOneAtomicInstanceCB`), everything else identical.

**Try:** the locals' declaration order. SROA and mem2reg put a loop header's phis in the order the allocas were
declared, and the copies follow the phis. Swapping only the two allocas in the unoptimised IR
(`-Xclang -disable-llvm-passes`, edit, compile the `.ll`) confirmed it; in that function the order the code needs
contradicts the DWARF's declaration lines, so it's a FAKEMATCH there (count declared before the pointer).
