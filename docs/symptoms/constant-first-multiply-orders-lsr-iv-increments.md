# Two strength-reduced IV increments in the other order: a constant-first multiply

Family: 4.5

**Symptom:** a loop that uses its counter in several multiplies (`Segment * 970`, `Segment * 900`, `Segment * 72`)
is the original's size, and the only difference is two of LSR's IV increments (`addw sb, sb, #0x3ca` and
`add.w r6, r6, #0x384`) swapped in the schedule, same registers, same line and column (the latch compare's).

**Try:** the increments come out in LSR's expansion order, which follows the IVUsers order, which is the use-list
order of the counter's phi. `-S -emit-llvm -Xclang -emit-llvm-uselists`, permute the phi's `uselistorder` line and
compile with `-Xclang -disable-llvm-passes`: half of the 120 orders of `Segment`'s five uses matched. A multiply written
constant first (`970 * Segment`) is commuted by InstCombine, and the swapped operand re-adds the use at the head of
the list: `CCoronas::RenderSunReflection` matched with `SideDistance = 30 + 970 * Segment / 20;` (and with the 72 one
either way). The line table can't show the order (LSR rewrites the multiply away), so try both spellings of each
multiply by a constant.
