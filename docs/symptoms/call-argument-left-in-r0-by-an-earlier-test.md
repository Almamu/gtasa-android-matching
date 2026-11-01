# Call argument left in r0 by an earlier test

Family: 4.4

**Symptom:** ours sets a constant argument right before a call (`movs r0, #0; bl CPad::GetPad`) and is two bytes
longer there; the original calls with nothing set up, r0 still holding a value an earlier test loaded
(`ldr.w r0, [sb, #0x59c]; cmp r0, #1; bhi ...; blx GetPad`).

**Try:** pass that value: the compiler can't turn a register known to be 0 or 1 into the constant 0, so the source
passed the loaded field. `CWeapon::DoBulletImpact`'s shake is `CPad::GetPad(pPed->GetPedType())` after the
`PEDTYPE_PLAYER1 || PEDTYPE_PLAYER2` test (player 2's pad shakes for player 2), not `GetPad(0)`. A logic fix even
where it doesn't close the size gap.
