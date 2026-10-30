# Negated flag test reuses an earlier compare

Family: 4.2

**Symptom:** the code and layout match, but a big function's literal pool has some branch's GOT entries in another
place (`skinmbr.cpp`'s `openglSkinAllInOneAtomicInstanceCB`: the reinstance path's `RQMaxBones`/`UseGpuSkinning`
entries first in the original, after the instancing path's in ours). Pool entries are created in the order
SelectionDAG visits blocks, a reverse post-order, so they follow which successor a branch lists first.

**Try:** the condition's form. `else if ((locked & rpGEOMETRYLOCKALL) || !reinstance)` followed by `if (!reinstance)`
(or `if (reinstance)`) reuses one `icmp ne` and lists the reinstance block first; `if (reinstance == FALSE)` makes an
`icmp eq` of its own and gives the original's order. The line table had the reinstance path (line 915) after the
instancing code (839-911), so it's the `else`.
