# The condition of a choice between two constructions is read before operator new

Family: 4.4

**Symptom:** the original reads the member that chooses between two constructions of the same class before the call
to `operator new`, and has one `new` for both; ours calls `new` first and reads the member after it (or has two).

**Try:** `if (c) return new X(a); else return new X(b);`: the identical `operator new` calls are hoisted above both
arms, after the test of `c`. A `?:` argument in one `new` reads `c` after the allocation
(`CTaskComplexLeaveCarAndFlee::CreateSubTask`, TaskCar.cpp).
