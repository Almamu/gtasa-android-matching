# Inner-loop argument read from the outer loop's element

Family: 4.9

**Symptom:** register allocation looks different across a whole function with nested loops over one array (other
stack slots, a pointer kept in a register in ours but reloaded from the stack in the original, extra copies at a
join, 28 bytes more in `CShadows::RenderStoredShadows`), while the calls, GOT loads and line table agree. In the
original, a call in the inner loop takes a field through a pointer computed for the outer loop's element
(`ldr r1, [sp, #0xb0]; ldrb r6, [r1]`, the slot holding `&asShadowsStored[ShadowNum].Type`), where ours reads the
inner element's (`pShadow->Type`).

**Try:** follow where each call argument's address comes from, back to the preheader that computed it: here the
source passes `asShadowsStored[ShadowNum].Type`, the outer element's field (equal to the inner one's by the `if` that
guards the call, but a different load after the calls in between). That one load changed which addresses stay live
and so the whole allocation.
