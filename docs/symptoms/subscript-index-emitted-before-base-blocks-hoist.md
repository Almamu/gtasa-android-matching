# A load of a loop's base pointer hoisted above the loop guard

Family: 4.5

**Symptom:** after a loop that walks a buffer (`p = s.pData` reloaded after a call), ours loads the pointer once
before the loop's entry test (`ldrd r0, r2, [r5, #4]; cmp r2, #1; blt`), the original loads it in the preheader and
again on the path that skips the loop (`cmp r2, #0; ble` to an `ldr r1, [r5]`), for code after the loop that reads it
too. A few bytes longer in ours.

**Try:** compute the element address with the index first: `&((T *)s.pData)[i / sizeof(T)]` instead of
`(T *)&s.pData[i]`. Clang emits an array subscript's index before its base, so the loop body no longer starts with
the same load as the code after the loop, and SimplifyCFG doesn't hoist the two into the loop header (which loop
rotation then copies above the guard). `CVehicleRecording::Load` (its `pVehState`; line 1344 has no code, so the
line table can't confirm the text).
