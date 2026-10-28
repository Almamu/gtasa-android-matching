# A vector's component stored once before it's scaled

Family: 4.3

**Symptom:** the original stores one component of a vector (`vstr s4, [sp, #0x34]`) right after computing a
difference, then stores all three again after multiplying them by a scale. Ours computes the scaled vector in one go
and stores each component once, a few bytes shorter.

**Try:** two statements, the difference first and the scaling into the same variable:
`vecShotVector = vecShotDestination - vecStartPos; vecShotVector = vecShotVector / pWeaponInfo->GetWeaponRange();`
(`CWeapon::FireAreaEffect`). Why the intermediate store survives is **unconfirmed**.
