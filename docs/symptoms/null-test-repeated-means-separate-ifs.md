# A pointer tested again after a failed compound test

Family: 4.2

**Symptom:** the original reloads and re-tests a pointer it has just tested (`ldr r0, [r6, #0x590]; cbz r0` again
right after `cbz r1` on the same field), so a null pointer takes two tests to reach the code after them. Ours tests it
once and is a few bytes shorter.

**Try:** two separate `if`s that each repeat the shared conditions, not one `if` block with nested tests:
`if (bInVehicle && pVeh && pLeaderVeh == pVeh) return A; if (bInVehicle && pVeh) return B;`
(`CTaskComplexGangFollower::CreateFirstSubTask`).
