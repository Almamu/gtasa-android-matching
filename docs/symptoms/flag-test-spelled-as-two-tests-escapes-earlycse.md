# A flag mask tested as one `&` where the original has two tests joined by `||`

Family: 4.8

**Symptom:** the same `flags & MASK` test comes up several times in a function. Ours matches everywhere but one
`if`/`else`: there the two arms' literal pool entries (or blocks reached through instruction selection's reverse
post-order) come out in the other order. In a sibling function, a single-bit test the original makes with
`ands rX, flags, #BIT` (an AND result reused) is a `lsls` in ours. The line table shows the tell: the compare's
column is far to the right of the condition's start (39 characters in, at the `||`), and the reused single-bit AND
carries the same line's column of the first operand's `&`.

**Try:** spell the mask as the two tests the columns point at, `(flags & 0x10) || (flags & 0x2)`, in every place
the function tests it. With `flags & 0x12`, EarlyCSE merges all the identical compares before InstCombine runs, so the
`icmp ne` stays multi-use and no branch is canonicalised to `icmp eq` with swapped successors. Written as two tests,
each `if` gets its own compare, InstCombine canonicalises it (swapping that branch's successors), and GVN merges them
only later. `BuildPixelSource` and `BuildVertexSource` (`RQES2ShaderBuilder.cpp`) both matched this way.
