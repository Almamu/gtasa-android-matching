# arm64: switch cases that `return` keep their own stores

Family: 4.1

**Symptom:** arm64 only: every case of a `switch` that ends `member = new CTask...(...); break;` sinks its store into
one block (`mov x24, x0; b join` in each case, one `str x24, [x19, #0x40]` at the join, line 0), where the original
stores in each case (`str x22, [x19, #0x40]; b ...`) and shares a store only between the two arms of an `if`/`else`
inside one case. armv7 matches either way.

**Try:** `return;` at the end of each case instead of `break;` (when nothing follows the `switch`). LLVM 5's
SimplifyCFG sinks common instructions into a block only when at most one of its predecessors ends in a conditional
branch: with `break`s the cases reach the switch's join together and their stores sink there; with `return`s each case
reaches the function's return block on its own, and only an `if`/`else`'s two-predecessor join merges its stores
(InstCombine). `CEventHandler::ComputePedEnteredVehicleResponse` and `ComputeVehicleDamageResponse` matched this way
(also the inner switches' `break`s). `ComputeDraggedOutCarResponse`, where code follows the `switch` and the original
shares one store among four cases, is something else: the branch folder, not SimplifyCFG
(`docs/symptoms/arm64-merged-case-stores-show-which-case-is-last.md`).
