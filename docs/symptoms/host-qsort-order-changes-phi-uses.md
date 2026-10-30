# The host's qsort changes a PHI's use order (unconfirmed)

Family: 4.9

**Symptom:** a bool local stays in a register with constants filled in on some edges where the original reloads its
stack slot, so tails that should merge don't (`-print-after-all` shows jump threading's SSAUpdater leaving a trivial
PHI that value propagation fills in). No source shape changes it; the order in which uses get rewritten depends on
the use-list order.

**Try:** suspect the host, not the source. The original was compiled on Windows, where LLVM's `array_pod_sort` is the
CRT's unstable `qsort`; our `ndk-clang` uses glibc's stable one. Loading an MSVC-CRT-style `qsort` into clang with
`LD_PRELOAD` (only 16-byte elements matter, probably instcombine's `SliceUpIllegalIntegerPHI` records) made
`CAutomobile::UpdateWheelMatrix` match unchanged, and changed no other unit of `src/` or `wip/` (617 compared).
Unconfirmed: the Windows host's exact `qsort` (r15c's Windows clang is probably mingw-built, so `msvcrt.dll`); verify
by running the Windows NDK's `clang.exe` under wine on the unit. The preload is not in `tools/cc.sh` (a toolchain
decision for the maintainer); the experiment is `experiments/host-qsort/msqsort.c`.
