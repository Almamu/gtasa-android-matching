# Two pointers swap registers at a join that jump threading built: the number of threading steps flips the phi order

Family: 4.9

**Symptom:** two locals assigned in a `switch` (here `pEntity` and `pSearchLight`, null except in their own cases)
get each other's callee-saved registers everywhere after the switch, and one path (the one that sets neither) zeroes
the other register first (`movs r5, #0` at the top of the airstrip case instead of the original's). Declaring the two
the other way round fixes the registers but also swaps the zeroings before the `tbh`, which the DWARF's declaration
lines contradict anyway.

**Cause:** the join after `if(pEntity || pSearchLight || ...) { if (pEntity) ... else if (pSearchLight) ... }` is
built by jump threading, and every threaded block renames the values defined in it through `SSAUpdater`, which
inserts the new phis at the front of their block in the order it renames them: each threading step reverses the
pair's phi order. Phi elimination copies the shared `null` into the first phi's register, so the parity of the
number of steps decides which pointer the coalescer merges with the zero and so which one the allocator queues first
(`-debug-only=jump-threading` lists the steps and the `JT: Renaming non-local uses of` lines; `-debug-only=regalloc`
shows the size each range ends up with). IR surgery (swapping the two phi lines in the final `-emit-llvm` output
and compiling it with `-Xclang -disable-llvm-passes`) confirms the order before you look for the source change.

**Try:** look for a statement the DWARF places elsewhere that adds or removes a threadable test on the way to the
join. `CRadar::DrawEntityBlip` (#59): `static bool8 dont_display` and `float Distance` are declared on lines 1129-1130,
after the switch (its last case ends at 1120), and `Distance` is computed under its own `if (bAirStrip)` (1132-1133)
rather than in the airstrip case; with that test the airstrip path threads once more and both pointers land in r5/r9
as in the original.
