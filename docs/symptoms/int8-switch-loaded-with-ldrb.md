# A switch on a signed byte or short the original loads with ldrb/ldrh

Family: 4.7

**Symptom:** a jump table or a compare chain over an `Int8` (`signed char`) or `int16` member loads it with
`ldrb`/`ldrh` in the original and `ldrsb`/`ldrsh` in ours; everything else matches. A `(UInt8)`/`(uint16)` cast on
the switched value matches, but contradicts the DWARF's type. Other switches on the same member in the same unit use
the signed load in both.

**Try:** the original wasn't a `switch`: write it as an `if`/`else if` chain of `==` tests on the member
(`x == A || x == B` for cases that share a body), in the cases' order. The cause, in this clang (LLVM 5): a C++
`switch` promotes the member, so the IR is `switch i32 (sext i8 x)`, and InstCombine only narrows a switch condition
by its known leading zero (or one) bits, which a `sext` doesn't have, so the sign extension stays and becomes
`ldrsb`. In a chain, each `(int)x == C` is narrowed to `icmp eq i8 x, C` first, SimplifyCFG merges the compares into
a `switch i8 x`, and CodeGenPrepare widens a narrow switch condition with a **zero** extension: `ldrb` (checked with
`-S -emit-llvm` on a probe). A `(UInt8)` cast reaches the same `zext` another way. The jump table and the case order
come out as a switch's, and the merged switch keeps the first test's line for all its compares. Fixed this way:
`CAEVehicleAudioEntity::JustGotInVehicleAsDriver`, `JustGotOutOfVehicleAsDriver` (`VehicleAudioType`) and
`ProcessDummyStateTransition` (`m_State`) (#730), `CEntity::PreRender`'s grenade/molotov test (#718),
`InteriorGroup_c::SetupPeds` (#448), `CTaskComplexPartner::CreateNextSubTask` (#433), `CBouncingPanel::ProcessPanel`
(two unmarked `(uint16)` casts), and `CAutomobile`'s constructor and `VehicleDamage` (wip, the same). Before them:
#539, #542, #570, #575 (`int16-compare-chain-loads-unsigned.md`).

A value read through `GetModelIndex()` (which returns a sign-extended 32-bit value) keeps the signed load even in a
chain; read the member (`CAutomobile::VehicleDamage`'s securica and RC tests). In `PreRender` the original's
`sxth` on the default path carries the chain's first line, probably the first test's `sext` reused by the later
`m_nModelIndex == MI_BEACHBALL` test (unconfirmed: compare `tools/lines.py --obj`). Not this family: the
`GxtCharMakeUpperCase` range test (#465), where the original truncates the 16-bit difference before comparing.
