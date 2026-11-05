# A compare before a call and its select after it: an `if`/`else` with the call in both arms

Family: 4.2

**Symptom:** arm64 only: the original computes a `?:`'s condition (`fcmp`, `cset w21`) before a call (`sinf`), keeps
the bool in a callee-saved register and selects the constant after the call (`ldr s1, [x8, w21, uxtw #2]`); ours
does the whole `?:` after the call, and writing the `?:` before the call moves the constant before it too. In the
line table the condition and the call's argument arithmetic share one row (the `if`'s condition column), and the
inlined call sits on the next line.

**Try:** the call in both arms of an `if`/`else`, each multiplied by its constant. SimplifyCFG hoists the arms' common
prefix (the argument arithmetic and the call) above the branch, the merged arithmetic loses its location (so it sits
on the condition's row) while the call keeps the then-arm's line, and the two `fmul`s by constants become a select
after the call. `CEntity::ModifyMatrixForTreeInWind` (Entity.cpp, `if (CWeather::Wind < 0.2f)` at 1876, the arm at
1877) matched with it.
