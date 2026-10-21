**Symptom:** a vector filled from three members, one of them adjusted by a condition (`z <= k ? 1000 : z + 2`): the
original converts that member first, keeps the comparison's flags across the next member's conversion (a
`mov.w r0, #0` where ours has `movs`) and selects with `it le` on `z + 2`; ours converts x and y first and selects
the other way round. Same size.

**Try:** assign that member first, then the others, then adjust it: `TestCoors.z = GetZ(); TestCoors.x = GetX();
TestCoors.y = GetY(); if (TestCoors.z <= -100.0f) TestCoors.z = 1000.0f; else TestCoors.z += 2.0f;`
(`CCarGenerator::DoInternalProcessing`). The line table still shows x, y, z in order.
