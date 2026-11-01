# The outer loop isn't rotated and a pointer stays live around it: the switch's default sets it to NULL

Family: 4.5

**Symptom:** a `while (count--)` loop over a `switch (count)` that picks a list (`pList = &...; break;` per case)
comes out with its `tbh` at the top and the cases jumping into the body, the list pointer kept in a stack slot and
reloaded in the inner loop, and the whole function's blocks in another order (idiff ratio 0.28 for a function within
2% of the original's size). The original has the `tbb` at the bottom of the function next to the return, and its
out-of-range case loads through a constant NULL (`movs r0, #0; ...; ldr sb, [r0]`).

**Try:** give the switch a `default: pList = NULL; break;`. Without it the out-of-range path keeps the previous
iteration's pointer, so the pointer is a phi live around the loop, which changes the CFG block placement sees. In
`CPhysical::ProcessCollisionSectorList` this alone moved the function from ratio 0.28 to 0.66 with every call in the
original's order.
