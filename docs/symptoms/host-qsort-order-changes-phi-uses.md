# The host's sorts change a use-list order

Family: 4.9

**Symptom:** the code differs where a value's uses are walked or rewritten in use-list order, and no source shape
changes it: a bool local stays in a register with constants filled in on some edges where the original reloads its
stack slot, so tails that should merge don't (`-print-after-all` shows jump threading's SSAUpdater leaving a trivial
PHI that value propagation fills in; `CAutomobile::UpdateWheelMatrix`); or `nonnull` lands on some calls' pointer
argument and not others (InstCombine's `isKnownNonNullFromDominatingCondition` looks at only the first 20 users), so
SimplifyCFG sinks different returns (`CTaskComplexGoToCarDoorAndStandStill::CreateFirstSubTask`, 444 bytes against
the original's 660).

**Try:** `tools/cc.sh` compiles with the original's host compiler, the Windows NDK r15c `clang.exe` under wine,
since 2026-10-31, so this shouldn't show up any more unless a unit is compiled with `GTASA_CLANG=linux` (the Linux
`ndk-clang`). To tell a host difference from a source one, compare the two: `experiments/wine-clang/bisect.sh`
finds the first pass where the two compilers' IR or use-list orders part. Equal elements go through a different
unstable sort on each host: `qsort` (LLVM's `array_pod_sort`: glibc's is stable, Windows' isn't; `UpdateWheelMatrix`,
which an MSVC-CRT-style `qsort` preloaded into `ndk-clang`, `experiments/host-qsort/msqsort.c`, also fixes; only
16-byte elements matter there, probably instcombine's `SliceUpIllegalIntegerPHI` records) and, probably, `std::sort`
(libc++ against mingw's libstdc++ 4.8, inlined into each binary so no preload helps; SROA's alloca slices in
`CreateFirstSubTask`, which `clang.exe` builds at the original's size). Measured over every `src/` and `wip/` unit
(2026-10-31), only these two units differ between the compilers (`docs/toolchain.md#the-windows-host`).
