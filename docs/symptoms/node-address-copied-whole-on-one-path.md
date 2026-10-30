# Paired node stores: an i32 phi in the original, two i16 halves in ours

Family: 4.9

**Symptom:** register allocation alone differs around two `CNodeAddress` stores after a swap (`OldNode`/`NewNode`),
one path building the value with `pkhbt` or `orr ..., lsl #16`; the original keeps the stored node as one 32-bit
value (a phi of the whole word), ours as two 16-bit halves.

**Try:** the direction of the swap, so the variable stored is copied whole on the swapped path (InstCombine then
folds `phi(trunc a, trunc b)` into `trunc(phi a, b)`). `CCarCtrl::JoinCarWithRoadSystem` matched with the swap done
when the dot product is `< 0.0f` and `OldNode = SecondClosestNode; NewNode = ClosestNode;` (it had the opposite test
and assignments). Hand-editing the emitted IR and compiling it with `-x ir -Xclang -disable-llvm-optzns` found the
shape first. Loop-carried nodes behave the same way (`GenerateCarCreationCoors2` rereads its current node from the
array at the top of the loop).
