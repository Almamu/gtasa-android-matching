# Bool test polarity follows the IR block order

Family: 4.8

**Symptom:** a `bool` (a parameter or a call result) is tested with `cmp #1; bne` in the original and `cbz` /
`cmp #0; beq` in ours, or the other way round, with the code otherwise the same. The test's polarity comes from the
order of the IR blocks at instruction selection. When the branch's true successor is the next block, SelectionDAG
inverts the test with an `xor`, which becomes `cmp #1; bne`. Otherwise the test stays `cmp #0` and block placement
turns it into `cbz`. So the source changed which block follows the test.

**Try:** change the shape so the blocks come out in the original's order, and check it with an IR edit first (move
the blocks in `-S -emit-llvm` output and compile it back with `tools/cc.sh --c f.ll f.o -Xclang
-disable-llvm-passes`; number the values first). In `CPopulation::GeneratePedsAtAttractors` the line table put the
civilian call (4783) before the cop branch (4787), and `if (!bInPoliceStation || ... > 70 ||
!PedMICanBeCreatedAtThisAttractor(...)) { civilian } else { cop }` matched; the columns fit it exactly. An
`else` that starts straight at a loop header gets its preheader placed right after the test by LoopSimplify, which
puts the else block next. In `CLoadedCarGroup::PickRandomCar` only a second `if (b == false)` instead of the `else`
kept the original's order (FAKEMATCH, #690). In `CPopulation::AddPedInCar` the first `&&` column (14) showed the
condition began with `bDriver &&`, not `DriverMI >= 0 &&`. Ours then matched, although the `or` SimplifyCFG builds
is still tested `DriverMI` first.
