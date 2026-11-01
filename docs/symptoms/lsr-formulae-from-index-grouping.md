# Two-dimensional index into a mip level: grouping the column term changes LSR's induction variables

Family: 4.5

**Symptom:** a nested loop reads a 2x2 block of the previous mip level, `lastImage + ((y * 2 + dy) * lastWidth +
x * 2 + dx) * 4`; ours keeps `lastImage` in a register inside the inner loop and walks one induction variable
`{4 + 8 * lastWidth * y, +, 8}`, the original keeps `lastImage + 4 + ...` and `lastImage + lastWidth * 4 + ...` per
row on the stack, indexes them with `{0, +, 8}`, and spills `lastImage` instead (`GetDataAsMips`, `texcreate.cpp`,
706 against 720 bytes). Statement order and declaration order changed nothing.

**Why / try:** the search space is too complex, so LSR's `NarrowSearchSpaceByPickingWinnerRegs` keeps the register
the most uses share (`-mllvm -debug-only=loop-reduce` with the assertions build prints "Narrowing the search space by
assuming %lastImage will yield profitable reuse"). With the column offset grouped,
`((y * 2 + dy) * lastWidth + (x * 2 + dx)) * 4` (or the column term first, or row and column scaled separately),
the formulae differ and the original's solution comes out: 720 bytes, matching. The line table can't tell these
forms apart (the address arithmetic is hoisted out of the statement's lines); try the groupings when a 2-D index's
induction variables differ.
