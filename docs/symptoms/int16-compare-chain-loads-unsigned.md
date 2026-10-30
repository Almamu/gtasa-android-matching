# An Int16 tested against a set of constants is loaded `ldrh`, ours `ldrsh`

Family: 4.7

**Symptom:** a jump table over an `Int16` member (`subs #base; cmp; tbb`) matches except for the load: the original
reads the member with `ldrh`, ours with `ldrsh.w`. The DWARF says the member is signed.

**Try:** write the tests as a chain of `==` compares joined with `||` instead of a `switch`. LLVM folds the chain into
a switch on the 16-bit value itself, which it can load zero-extended; a C++ `switch` promotes the value to `int` first,
so it needs the sign extension. `CControllerConfigManager::AffectControllerStateOn_ButtonDown`'s first-person camera
test (`TheCamera.Cams[TheCamera.ActiveCam].Mode == 7 || ... == 51`) matched this way.

The same goes for `int8` fields and for `if`/`else if` chains with different bodies per value: LLVM folds the chain
into a switch on the narrow value and loads it `ldrb`/`ldrh`. The folded switch keeps the **first** test's line for
all its compares and lowers the cases in value order, so a line table with every compare on one line and the cases
tested in value order doesn't rule out a chain. Fixed this way (#539, #542, #570, #575): `CTaskInteriorUseInfo::
CreateNextSubTask`, `CTaskSimplePlayerOnFoot::PlayerControlZelda`, `CPopulation::ArePedStatsCompatible` (the
`< PEDSTAT_GANG1` test as `== PLAYER || == COP || == MEDIC || == FIRE`, which folds to an unsigned range check) and
`CFont::Initialise`.

An ordered test needs the sign extension as well. `ePedMoveState <= PEDMOVE_STILL` on an `int16` member loads it
`ldrsh`. The original loads it `ldrh` and tests `cmp #1; bhi` (unsigned), which is
`== PEDMOVE_NONE || == PEDMOVE_STILL`. In `CEventHandler::ComputePlayerCollisionWithPedResponse` this changed the
code enough that it looked like a tail merge (72 bytes short). It and `ComputePedCollisionWithPedResponse` matched
once the test was written that way (#116).
