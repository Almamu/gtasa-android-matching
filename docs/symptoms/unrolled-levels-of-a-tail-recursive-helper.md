# Unrolled levels of an inlined helper that was tail-recursive

Family: 4.4

**Symptom:** a helper inlined into a loop body shows up unrolled a fixed number of times (five levels of "load child,
create it if null"), and the line table puts its test at the function body's indentation with no row for a loop;
a `for (; depth > 0; depth--)` loop only inlines when marked `inline` and differs by a few instructions.

**Try:** the recursive form, `if (depth == 0) return root; ...; return Helper(..., child, depth - 1);`: tail-call
elimination turns it into a loop, which inlines without `inline` and unrolls on the constant depth
(`AllocateToLeaf` in `_rwPalQuantAddImage`; `if (depth == 1) InitLeaf(...) else InitBranch(...)` was the order that
matched).
