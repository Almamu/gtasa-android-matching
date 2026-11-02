# A value switch's compare chain and preloaded value come from its first blocks

Family: 4.1

**Symptom:** a small `switch` that only picks a value (`case X: v = N; break;`), lowered as a pivot and two compare
chains. One value is preloaded before the compares. In each chain, the last case is if-converted (`it eq; vldreq`)
and the others branch to small blocks. Ours preloads another value, compares a chain's cases in another order
(another case if-converted), or merges two equal-valued cases into `it ne; cmpne`. The literal pool may also be in
another order.

**Try:** most of this is fixed by the source order of the first case blocks, not by the case list.
- The preloaded value is the first case group's value: SimplifyCFG folds the first empty case block into the join's
  phi, so that value reaches the join straight from the switch block. Every other value then keeps a block.
- `SelectionDAGBuilder::lowerWorkItem` sorts a chain's clusters by probability (all equal here, so value order). It
  then moves the cluster whose block is the next one after the chain's compare block to the end of the chain. For
  the right half of a pivot, that next block is the first case block after the switch in source order.
- Two equal-valued case blocks adjacent in the source came out merged into `it ne; cmpne` once.
- The pool order is the reverse of the case list left after `removeCase` (see 4.1's empty-label rows).

`CVehicle::GetPlaneGunsRateOfFire` (#735): with the default first, ascending with 520 and 576 moved matches, and so do
about 9,700 of the 10! orders of its ten cases. When the code allows that many orders, say so and stop searching.
