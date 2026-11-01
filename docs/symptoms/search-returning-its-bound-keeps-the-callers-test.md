# A search returning its bound keeps the caller's not-found test; a constant sentinel folds it

Family: 4.5

**Symptom:** an inlined search loop (`for (i = 0; i < n; i++) if (match) return i;`) whose caller picks between two
values on the result. The original's loop exits go straight to the two arms (no compare after the loop, the "found"
arm uses the index directly), and LSR keeps a scaled index (4·i, reused for the found arm's `array[i]`) plus a
separate counter for the bound. Ours keeps a `cmp n, bound` at a join of the "found" and "zero-trip" paths, and a
pointer IV in the loop; a few bytes longer.

**Try:** return a constant sentinel when nothing is found (`return (RwUInt32)-1;`) and test it in the caller
(`n != (RwUInt32)-1 ? a[n] : other`). Jump threading only folds a compare whose operand is a constant on each incoming
path (`ComputeValueKnownInPredecessors` gives up on a non-constant right-hand side), so returning the bound
(`return iospec->numClustersOfInterest;`), a `break` with `return i`, or a `<` test all keep the compare, while the
sentinel folds it on the not-found and zero-trip paths and leaves the found path its own exit, which changes LSR's
choice too. `_IoSpecSearch4Cluster` in `src/RWMBR/SDK/src/pipe/p2/p2dep.cpp` (inlined into `_PropDownElimPath` and
four times into `_rxChaseDependencies`).
