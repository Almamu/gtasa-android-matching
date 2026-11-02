# `!x` against `x == false` decides whether a bool's phi is sliced

Family: 4.8

**Symptom:** a local `bool` set in several branches (a vehicle/ped chain) and tested again after it. The original
sends its constant-`false` paths through one extra block at a closing `}` that only does `cmp rN, #0; movne rN, #1`
before jumping on; ours jumps straight past it, the `&&` tests on the flag come out in the other order, and the
flag ends up in another register. In the IR the original keeps the flag's i8 phi to the end of the chain, with an
`icmp ne (and i8 %phi, 1), 0` in that block; ours has InstCombine's SliceUpIllegalIntegerPHI turn the phi into an i1
phi, with the compares moved into its predecessors, and the empty block folds away.

**Try:** the polarity of an enclosing `if` (`if (m_bIdleOn == false)` instead of `if (!m_bIdleOn)`). InstCombine's
worklist is a DFS that pops a block's last successor first. `!x` makes clang swap the branch's successors, so the
`if`'s body is visited first, the phis before the flag's later use; slicing then sees only truncs and runs. With
`== false` the code after the `if` comes first: the later use's trunc is canonicalised to an `icmp` on the phi and
FoldOpIntoPhi puts it into the phi's block, so the phi has a non-trunc user and is never sliced. The line table
tells them apart: with `x == false` the load, compare and branch all sit at the condition's first column; with `!x`
the load is one column later. `CCamera::CamControl` (Camera.cpp, idiff 0.894 to 0.909; not applied yet because the
function also needs other changes to keep its size).
