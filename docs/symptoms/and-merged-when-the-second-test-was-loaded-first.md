# A branch with no zero-heuristic weight: an `&&` whose other value was loaded first

Family: 4.2

**Symptom:** every instruction of a loop lines up but the register allocation differs throughout it (GPRs and the
callee-saved S registers), with a same-size or slightly bigger function. Adding `!prof` weights to each IR branch in
turn (`-S -emit-llvm`, then `-Xclang -disable-llvm-passes`) finds one test of a value against 0 that only matches at
about 50:50 (anything from 5:4 to 20:12), where clang's zero heuristic gives it 37.5%. In the original the next
test's compare has no row of its own (a line-0 row inside the inlined getter that loads it), and the zero test's
branch has the first `&&`'s column.

**Try:** write the test whose value an inline getter loads first in the `&&`, before the test of a value that an
earlier statement already loaded: `pPed->GetPedType() != PEDTYPE_GANG2 && FireType == FIRETYPE_MELEE && ...` (with
`eFireType FireType = ...->GetWeaponFireType();` just above), not `FireType == FIRETYPE_MELEE && pPed->GetPedType()
!= PEDTYPE_GANG2`. With both loads in the first block, SimplifyCFG merges the two tests into an `and` (the second
block only has a compare left), and codegen splits it back with the `FireType` test first and no zero-heuristic
weight on it. `CPlayerPed::HandleTapToTarget`'s ped loop (with `&` instead it matches too, but the column says
`&&`). Why the split branch keeps no heuristic weight is unconfirmed (check `-debug-only=branch-prob` on the IR
after CodeGenPrepare).
