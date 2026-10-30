# A function returning one of two references compares the other way

Family: 4.2

**Symptom:** a short function that returns one of two references after a type test and a sign test
(`ldrsb.w r1, [r0, #0x48f]; cmp r1, #0; blt`) comes out with `cmp.w r1, #-1; ble` (the same layout, the other
compare) when written with an early `return` inside nested `if`s. `> -1`, `!= -1`, `< 0` with the returns swapped and
an `int32` copy of the index all differ.

**Try:** one return of a conditional expression: `return GetIsTypeVehicle() && ((CVehicle *)this)->m_nSpecialColModel
>= 0 ? CVehicle::m_aSpecialColModel[...] : CModelInfo::GetColModel(m_nModelIndex);` (`CEntity::GetColModel`, which the
DWARF gives no local; a pointer local assigned in an `if`/`else` gave the same code). It also fixed the function it's
inlined into (`GetDistanceFromCentreOfMassToBaseOfModel`, 4 bytes shorter).
