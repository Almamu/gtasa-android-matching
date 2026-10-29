# Loop index used after the loop

Family: 4.5

**Symptom:** after a loop, the original computes a bound-derived value in the exit block (`sub.w sb, r0, #3` for
`m_width - 3`) and, on the path that skips the loop, keeps a constant in a callee-saved register from the entry
(`mov.w sb, #3`), which then also stands in for other uses of that constant. Ours computes the value once at the entry
from a local (`right`) and spills it. The DWARF declares the loop variable at function scope, not in the `for`.

**Try:** use the loop variable after the loop (`left + i` rather than `right`): IndVarSimplify rewrites its exit
value in the exit block, and the skip path's `i = 0` becomes the constant. `Interior_c::Shop_FurnishAisles`'s last
two `AddGotoPt` calls (`wip/Code/Interiors/InteriorShop.cpp`) went from 0.72 to 0.83 of its instructions aligned.
