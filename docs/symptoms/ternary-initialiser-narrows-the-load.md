# A `?:` initialiser narrows a load an if/else assignment keeps whole

Family: 4.7

**Symptom:** A `uint16` local set from a 32-bit field or a constant (`CurrentWeaponType = GetWeaponType()` or `0`)
is loaded with `ldrh` in the original and compared without `uxth` afterwards (`cmp r0, #0x20; it eq; ...;
sub.w r1, r0, #0x16; cmp r1, #0xa`); ours loads the full word (`ldr.w`) and adds `uxth` before each compare.

**Try:** Initialise it with a `?:` in its declaration: `uint16 CurrentWeaponType = FindPlayerPed() ?
FindPlayerPed()->GetWeapon()->GetWeaponType() : 0;` (`CStats::ConstructStatLine`, case 328). The conditional's
value is an `int`, so the phi is i32 and the truncation to `uint16` comes after it; the zero-extended uses fold into
`and 0xffff` and the load is narrowed to `ldrh` in the arm. With an if/else assigning the local, the phi is an i16
that the backend promotes with an any-extend, which keeps the full load. The line table showed it: both calls are on
the declaration's line (1351), at columns 35 and 53.
