# A switch whose cases update different globals becomes a lookup table of their addresses

Family: 4.1

**Symptom:** a `switch` whose cases each increment (or store to) a different global is a jump table in the
original, with one small block per case that loads its global's address and branches to a shared
load/add/store tail. Ours is a fraction of the size: a range check, a hole bitmask, and one load from a
`.Lswitch.table` of the globals' addresses in `.data.rel.ro`. The original's shared tail is only codegen's tail
merging; ours sank the identical `load; add; store` of every case into one block with a phi of the addresses,
which SimplifyCFG then turned into a table.

**Try:** end each case with `return;` instead of `break;` when the switch is the last thing on its path. The
cases then branch to the function's single return block, whose other predecessors (early returns, the other
`if` arm) have no matching instructions, so SimplifyCFG doesn't sink the cases' code, no phi of addresses forms,
and the switch stays a jump table. `CPopulation::UpdatePedCount` (`wip/Code/Peds/Population.cpp`) matched this way,
and its inlined copy in `AddPedInCar` came out the original's size. The line table can't tell `return;` from
`break;` here (neither leaves a row of its own). Compiling with `-mllvm -simplifycfg-sink-common=false` also
matches, which confirms the cause, but the original wasn't built that way: about 40 matching functions elsewhere
change with it. Same idea as the `CPedToPlayerConversations::Update` row in §4.3 (leave an arm with `break` or
`return` so the arms don't meet).
