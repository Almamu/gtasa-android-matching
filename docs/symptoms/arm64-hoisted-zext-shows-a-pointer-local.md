# arm64's lone `mov wN, wN` at the top of a loop body shows a pointer local

Family: 4.9

**Symptom:** armv7 matches; on arm64 the original has one `mov w11, w11` (a zero-extension of a 32-bit counter) at the
top of a loop body and then `add xA, xB, x11, lsl #4` in two later blocks, where ours folds the extension into each
use (`add xA, xB, w8, uxtw #4`) and is one instruction shorter.

**Try:** a pointer local set from the indexed element at the top of the body (`RxPipelineRequiresCluster *reqdCluster
= &toPipeline->inputRequirements[i];`) instead of indexing the array at each use. The local's single GEP leaves its
`zext` in the header block, where ISel can't fold it into the users' addressing in other blocks. The DWARF lists the
local (`[abstract only]` when it's optimised out), and its line's columns hold the array's load and the extension.
`_rxEmbeddedPacketBetweenPipelines`'s inlined `rxPacketCrossPipelineAlignClusters` (#1750).
