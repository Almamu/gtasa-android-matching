# Stores to one object come out with the first two swapped

Family: 4.3

**Symptom:** a run of member stores (constructor, `Init`, a block of flag resets) comes out in the line table's
order except that the first two are swapped, and again around the 20th and 21st; or it only matched in an order a
search found, against the line table; or merged stores (`strd`, `vst1`, a word store over several bools) cover
other members than ours.

**Cause (LLVM 5's source, checked with test functions):** after a call, a store through another pointer or the
start of a block, the DAG combiner takes a run of stores to one base (`this`, a global) off their chain
(`DAGCombiner::findBetterNeighborChains`): each store is re-chained to whatever it may alias above the run. The
first store already hangs there, so it keeps its chain and the token factor lists it after the second; the
bottom-up scheduler then emits the stores in that list's order, so a run `a b c d` of equal-priority stores comes
out `b a c d`. The alias walk gives up after 18 nodes (`GatherAllAliasesMaxDepth`), so stores 20 and 21 of a run
swap the same way, then 39 and 40. Stores whose values need computing are placed by the scheduler's priorities
instead (they rarely follow the rule). Merges then work on what hangs off one chain: `MergeConsecutiveStores` sorts
the stores sharing a chain by offset and merges from the lowest (the merged store takes that store's line), so
which members end up in one `vst1`/`strd` depends on which were re-chained together. Before all that, MemCpyOpt
turns 4 or more stores of one byte value (zeros, `-1`, `0.0f`) to nearby offsets, with nothing touching memory
between them, into a `memset` placed after the last store it scanned, with the line of the *second* store it
scanned (`tryMergingIntoMemset`): several store instructions on one line and column are that memset (a word and a
byte store for 5 bools, say).

**Try:** `tools/storeruns.py BIN MANGLED [--obj our.o]` lists each run with lines and the order the rule gives back;
when it agrees with the line table, write that order. When it doesn't, look for what changes the runs: a missing
local or temporary (`tools/locals.py`), a statement in the gaps of the line numbers, a store between that ends a
run. `CCopPed::AddCriminalToKill` (#217) matched in the line table's order once the two bitfield statements were
told apart by their columns (`bWantedByPolice` first, see `bitfield-rmw-lines-bracket-the-statements.md`). Still
open: #442 (`CAEScriptAudioEntity()` in AudioEngine's static constructor: one store placed differently in every
line-consistent order), #530 (pedless `Initialise`: the five bools are one memset, `m_bPlayingSpeech` its first
store; `m_bFemale` comes out before `m_PedType`), #576 (`CCamera::Init`: the original merged the four Z extras, so the
three ground values weren't on their chain).
