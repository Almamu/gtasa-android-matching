# A call before a loop's first test: the body and the code after the loop both start with it

Family: 4.5

**Symptom:** the original calls a function once before a `while` loop's first test and again at the bottom of the
body, with both calls on one line row (the loop body's first statement); ours has a separate row for a call
written before the loop. Operands of what follows the call in the body can also come out swapped (`vadd q5, q7, q5`
against `vadd q5, q5, q7`).

**Try:** start the loop body with the call and repeat it right after the loop: `while (cond) { f(&x); use(x); i++; }
f(&x); ...`. SimplifyCFG hoists the identical call from the body and the exit into the header, and loop rotation
copies it ahead of the first test. `ImageResampleGetAvgPixel` (inlined into `RwImageResample`,
`src/RWMBR/SDK/src/baresamp.cpp`, lines 174-186) matched that way, with the body's add written
`RwRGBARealAdd(_rrpCol, &rrAdd, _rrpCol)` for the `vadd` operand order.
