# A loop's base register at another field: LSR's tie-break follows the index's use-list order

Family: 4.5

**Symptom:** a loop over an array of structs, indexed (no pointer local in the DWARF), where the original's base
register points at a middle field (the others reached with negative offsets) and ours at another field, often the
struct's start. Everything else is the same; the size can differ by a few bytes (negative offsets need 32-bit
encodings).

**Why:** when there are too many formulae, loop strength reduction narrows them with
`NarrowSearchSpaceByPickingWinnerRegs` (`build/clang-r15c-src/llvm/lib/Transforms/Scalar/LoopStrengthReduce.cpp`).
It keeps the register that the most uses can share. `GenerateCrossUseConstantOffsets` offers only three candidates:
the smallest field offset, the largest, and the one at or above their midpoint. They usually tie, and the first one
in `RegUses` wins. That order comes from the IVUsers order, which is the use-list order of the index value (e.g.
`n - 1`): newest user first. GVN's scalar PRE recreates a field GEP when its load and store sit in blocks that don't
dominate each other (a test in an `&&`, then a store after the join). That puts the recreated GEP first in the list,
so its field wins. Trace it with `tools/cc-debug.sh ... -mllvm -debug-only=loop-reduce`: look for "Narrowing the
search space by assuming X will yield profitable reuse".

**Try:** to confirm, emit the IR with `-S -emit-llvm -Xclang -emit-llvm-uselists`, permute the index's
`uselistorder` line and compile with `-Xclang -disable-llvm-passes`. In `_rxEmbeddedPacketBetweenNodes`
(`src/RWMBR/SDK/src/pipe/p2/p2altmdl.cpp`), 600 random orders matched exactly when the `numAlloced` GEP came before
the `flags` and `clusterRef` ones. Then look for the source shape that gives that order. There, clearing
`flags`/`stride` as one word (or a `memset` over them) does, but it's a FAKEMATCH with no evidence (#1062). Store
order alone changes nothing: the PRE'd GEP is always the newest.
