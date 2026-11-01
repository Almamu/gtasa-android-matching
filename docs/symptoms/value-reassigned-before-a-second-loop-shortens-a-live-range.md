# Registers swapped around two loops: the original reassigns a value before the second loop

Family: 4.9

**Symptom:** two consecutive loops over a track (`CTrain::ProcessControl`'s rear and front positions) and every
instruction aligned, but two floats (the position and `CurrentDist`) have each other's registers through the first
loop and the code after it. The original's second loop compares against a freshly computed `CurrentDist` (a
`vdiv` result after the first loop) where ours still uses the first loop's phi; the greedy allocator assigns the
longer live range first, so ours gives `CurrentDist` the first free register.

**Try:** reassign the variable before the second loop as its body does (`TempCurrentNode = CurrentNode;
CurrentDist = pTrackNodes_T[TempCurrentNode].GetLengthFromStart();`): GVN merges it with the earlier identical
computation, the first loop's value dies at the loop exit and the allocation follows the original's. Find which
value the original uses by following the compare's register back to its definition.
