# Reassociate's ranks follow phi and load order

Family: 4.6

**Symptom:** in one `fmadd` (or other commutative op) of a group, the operands come out the other way round from the
original, and the others agree (arm64 `fmadd s1, s6, s18, s5` against `fmadd s1, s18, s6, s5` for the red component
only), after a change that moved a loop header's phis.

**Try:** Reassociate canonicalises every commutative operation by rank (the higher-ranked operand first), even a
`fmul` without fast-math. A block's phis, loads, stores and calls get consecutive ranks in their order in the block
and everything else is one more than its highest operand, so a scale computed from a phi (`sub`, `sitofp`, `fmul`:
phi + 3) ties with a component loaded right after that phi (load + 2, `uitofp`, `fmul`) and wins against later ones.
Moving one phi in front of or behind another changes which components swap. `baresamp`'s `ImageResampleGetSpan`: an
extra quick-path alloca gave the loop the original's phi order (rpSpan before nPos) but put rpSpan's phi between nPos's
and the first load, and the red `fmadd` swapped; the original keeps nPos's phi directly before the loads, so its source
gets rpSpan's order another way. Check the header's phi order in the IR just before Reassociate (`-print-after-all`).
