# A struct's undefined spill stores and two hoisted constants' registers swapped: SROA's second batch

Family: 4.9

**Symptom:** a loop function matches but for two constants hoisted out of the loop getting each other's registers
(`mov.w fp, #0; mov.w sb, #1` against the original's `sb`/`fp`), and so every call that passes them, plus two
undefined spill stores before the loop in the other order (`str r1, [sp, #0x34]; str r1, [sp, #0x38]`). The values
are the x/y slices of a `CVector` local that isn't initialised and is copied into in the loop (`vecBestPositionCar`).
Line table, locals, location lists and block layout all agree.

**Try:** check the loop header's phi order: emit the IR (`tools/cc-debug.sh X.cpp x.ll -S -emit-llvm`), reorder the
header phis by hand and run only the back end (`clang -x ir -c x.ll -Xclang -disable-llvm-passes` with the cc.sh
flags). `CPed::PositionAnyPedOutOfCollision` matched with its two vectors' phis as z/y/x then z/y/x, where ours had
the car vector's as x/y. Aggregates that escape into a not-yet-inlined call (a default-constructed `CVector`: its
empty constructor is a call at the first SROA) are promoted in SROA's second run, after inlining, as one batch with
§4.9's mem2reg quick-path walk: `-mllvm -debug-only=sroa` shows that run's `Rewriting alloca partition` order (from
the last alloca to the first). There, a temporary bound to an inline's `const CVector &` parameter
(`SetPosition(CVector(v))`, `(a - b).MagnitudeSqr()`) also survives the first SROA and takes the quick path, so every
such temporary shifts which slices are pulled from the end of the list. Two more quick-path slices than ours put the
car's slices in reverse. Temporaries leave no DWARF variable and no line row, so where the original had the extra
one is a guess (FAKEMATCH, #1215).
