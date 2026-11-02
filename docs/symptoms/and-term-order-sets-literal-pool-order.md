# The `&&` term order shows only in the literal pool

Family: 4.1

**Symptom:** every instruction matches but the PC-relative loads' offsets: two blocks' literal-pool entries come in
the other order (the else-if's float constants after the if-block's GOT entries in ours, before them in the original).

**Try:** swap the terms of the `if` that chooses between the two blocks. Instruction selection visits blocks in
reverse post-order, so the branch's successor order decides which block's constants are created first; merged and
split `&&` terms (the §4.2 row on the second term tested first) change that order without changing the code.
`CWeapon::FireInstantHit` matched with `if (pThisPed->GetPlayerData() && fAccuracy != 0.0f)` (not `fAccuracy != 0.0f
&& ...`); its columns fit: the `vcmp` at the `&&`'s column (33) and the branch at `GetPlayerData`'s inline line.
