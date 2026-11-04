# An `||` in a threaded test reverses the phis behind it

Family: 4.9

**Symptom:** a `switch` (or a chain of `if`s) only sets bool flags, and a test on one of them right after it is
threaded away (each case goes straight to its side). The code inside the block behind the test differs only in
registers and phi copies. IR surgery on the optimised IR (`-S -emit-llvm -Xclang -emit-llvm-uselists`, edit, compile
the `.ll` with `-Xclang -disable-llvm-passes`) finds the fix: that block's flag phis in the reverse of mem2reg's
order (the order the flags' allocas give everywhere else). No declaration order, quick-path change or dead statement
gives it, because mem2reg isn't where those phis come from.

**Try:** an `||` in the test with a flag that's implied anyway, such as `if (bPickUpCars || bPickUpRCTiger)` with the
RC Tiger case not setting `bPickUpCars` (`CRope::Update`, Ropes.cpp, #1203). With a plain `if (flag)`,
JumpThreading factors the true cases into a `.thr_comm` block and folds the test right away: the block behind it is
merged with its one predecessor, and the factored block's phis (mem2reg's order) are kept. With the `||`, the block
behind the test still has the second operand's test as a predecessor, so the phis SSAUpdater put there (in reverse,
each at the front) survive, and JumpThreading's empty-block cleanup folds the `.thr_comm` phis into them. A fix by
IR surgery that only reverses the phis of one block is the hint: compare the arm64 build too, where the alloca
population (and so mem2reg's order) differs but the block still comes out reversed.
