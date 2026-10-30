# A position loaded twice for one call's arguments

Family: 4.4

**Symptom:** the original loads an entity's matrix pointer twice (`ldr r2, [r0, #0x14]` for `x`, again for `y`)
before one call, with the entity picked by a select; ours CSEs the load.

**Try:** an `if`/`else` of two calls that SimplifyCFG sank into one: `if (ped->bInVehicle) d =
f(ped->m_pMyVehicle->GetPosition().x, ...->y); else d = f(ped->GetPosition().x, ped->GetPosition().y);`. The DWARF had
both `GetPosition` inlines on the second call's line and the vehicle load on the first's (`CPlayerInfo::Process`'s
`CalcRoadDensity`).
