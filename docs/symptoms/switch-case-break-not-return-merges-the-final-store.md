# A case that breaks instead of returning merges its final store

Family: 4.2

**Symptom:** a big `switch` whose cases all end with a store to the same member (`m_State = X;`): in the original
one case's store is a `mov w8, #C` and a branch to the shared `strb w8, [...]` before the `ret`, in ours it has its
own `strb` and branches past the shared one. armv7 can give the same bytes either way.

**Try:** `break;` instead of `return;` after that case's store. SimplifyCFG sinks the stores of every block that
falls into the switch's exit into one store of a phi; a `return` jumps to the return block instead and keeps its own
store. `CAEVehicleAudioEntity::ProcessPlayerVehicleEngine` (arm64): five `m_State = AE_STATE_CAR_OFF; return;` were
all `break`s; fixing one at a time shows the next (`tools/idiff.py -m`, one extra `strb` each).
