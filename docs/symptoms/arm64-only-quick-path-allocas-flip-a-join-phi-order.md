# Allocas only one build has flip a join block's phi order between the builds

Family: 4.9

**Symptom:** A function matches on armv7, and on arm64 two zeroing `mov wN, wzr` (the copies into a join block's
phis) come out in the other order. Declaring the two locals the other way round fixes arm64 and breaks armv7, every
declaration order does one or the other, and the two originals zero them in opposite orders. The locals have their
address taken (`SaveDataToWorkBuffer(&x)`), so they are promoted by the SROA that runs after inlining, not the first.

**Why:** that SROA hands mem2reg its promotable allocas from the last in the entry block to the first; an alloca on
mem2reg's quick path (one store, or all uses in one block) is replaced by the list's *last* entry, and a block's phis
end up in the reverse of the processing order (`mem2reg-phi-order.md`, folded into §4.9, which `tools/m2rorder.py`
models for the first SROA only). An arm64-only local (here `CRunningScriptSerialize`, whose uncopied fields and
`memcpy`d name become two quick-path partitions at the front of the list) changes which allocas get pulled forward,
so the same source gives different orders on the two builds. A local written another way can flip it on one build
only.

**Try:** list the second SROA's allocas (an assertions build of the compiler with `-mllvm -debug-only=sroa` prints
"SROA alloca:" in processing order; the debug build keeps value names, so `-print-after-all` shows which phi is
which), mark which take the quick path (InstCombine's `storemerge` turns an `if`/`else` pair of stores into one), and
simulate the list for both builds. Look for a local whose quick-path status the source could change (an `if`/`else`
that InstCombine merges into one store against an initialiser plus an `if`) and check that shape against the line
table. `CTheScripts::Save` (savegame_overlay.cpp) matched both builds with `int StreamedScriptIndex = -1; if (...)
StreamedScriptIndex = ...;` (the line table puts its save on 2697 and the next local on 2699, leaving no room for an
`else`) and the four `UInt32`s in the DWARF's order (`loop, EntType, BuildingIndex, EntityIndex`).
`tools/build-debug-clang.sh` builds only the ARM target; for arm64 traces, configure the same sources with
`-DLLVM_TARGETS_TO_BUILD="ARM;AArch64"` into a scratch directory (about 15 minutes at -j8) and call its `clang` with
`tools/cc.sh`'s arm64 flags.
