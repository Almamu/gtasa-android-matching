# A scanned value never loaded means another variable is passed

Family: 4.4

**Symptom:** a call built from `sscanf`ed locals has the same instructions as ours but loads its float arguments in
another order and into other registers, with a size difference (16 bytes in `CWaterLevel::WaterLevelInitialise`),
and one of the locals' stack slots is never read in the original's block.

**Try:** map each load to its local through the DWARF's stack offsets (`llvm-dwarfdump --show-children`) and each
merged value to its argument slot: the original passes another local in that place. `WaterLevelInitialise` passes
`flowY2` as the first quad corner's flowY (`flowY1` is scanned and never used: a slip in the game, kept).
