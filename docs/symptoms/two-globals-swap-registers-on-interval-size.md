# Two long-lived values swap registers: greedy's order is their interval sizes

Family: 4.9

**Symptom:** arm64 (or any target): two values live across several blocks have each other's registers from the first
use on, and everything else aligns. Every instruction is in the same order in the final code.

**Try:** Greedy allocates global intervals largest first, and the size counts slot distance from before the machine
scheduler. Dump `-mllvm -print-after-all` (the release `ndk-clang` does this with `GTASA_CLANG=linux`; the debug
clang has no AArch64), add up each value's segments from the slot numbers after the scheduler (they aren't
renumbered), and see how much one needs. A tie goes to the lower virtual register. Then look for a statement order the load/store
optimiser or scheduler hides: `CLoadMonitor::EndFrame` (#1854) stores `m_NumFramesThisSec = 0` before `m_LastTime =
mstime`, which lengthens `mstime` by 32 slots; the `stp` of the two still carries `m_LastTime`'s line. Swapping the
two stores in the IR first (`docs/decompiling.md` §5) confirms it in one compile.
