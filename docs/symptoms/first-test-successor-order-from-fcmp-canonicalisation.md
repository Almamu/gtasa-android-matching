# A test chain placed out of line: InstCombine's fcmp canonicalisation decides a placement tie

Family: 4.2

**Symptom:** every instruction of an `&&` range test matches, but after the first test the original falls through
into the rest of the chain and puts the shared fail block (phi copies, then the join) out of line. Ours falls into
the fail block and sends the chain to the end of the function. The `-debug-only=block-placement` trace shows a 50/50
tie on the first test's branch, and MachineBlockPlacement takes the branch's first successor. A single-use
`br (fcmp oge|ole|one)` always reaches InstCombine, which inverts it (`ult`/`ugt`/`ueq`) and swaps the successors
(`visitBranchInst`), so the fail block comes first. `!(a < b)`, `||` chains, `&`, an empty then-block or a flag
variable all compile the same way.

**Try:** check it with IR surgery first: flip that one branch to `oge` with the successors swapped and compile with
`-disable-llvm-passes`. If that matches, the first compare has to stay non-canonical. A negation evaluated as a
value does it: clang emits an `xor`, and InstCombine folds it into `fcmp uge` before it visits the branch. In case
1456 of `CRunningScript::ProcessCommands1400To1499` (script8.cpp), `(bool)!(NewX < temp_float1) && ...` matched. That
cast is a FAKEMATCH (#1015): the line table's column fits no cast, so the original's real shape is still unknown.
