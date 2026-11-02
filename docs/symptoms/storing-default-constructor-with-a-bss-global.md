# A storing default constructor and a global in .bss

Family: 4.10

**Symptom:** a class's inline default constructor stores constants (`RQVector()`: 0, 0, 0, 1) in one unit's
inlined copies, but a global of that class in another unit is in `.bss` with no static initialiser, so the storing
constructor seems to apply to one unit only (it moves the global to `.data`).

**Try:** construct the global with explicit zeros (`RQVector contrastAdd(0.0f, 0.0f, 0.0f, 0.0f);`): GlobalOpt
folds the static initialiser to an all-zero constant, which goes to `.bss`, like the global beside it built with
four ones goes to `.data`. The constructor's form can come from the columns of its inlined stores: `RQVector.h:29`
columns 15 and 33 are the `x` and `z` initialisers of a one-line, tab-indented
`RQVector() : x(0.0f), y(0.0f), z(0.0f), w(1.0f) {}` (a body of assignments would have the statements' columns).
