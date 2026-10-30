# Clone's argument evaluated before the base constructor

Family: 4.4

**Symptom:** a `Clone()` calls a virtual on a member (`ldr r0, [r4, #8]; ldr r1, [r0]; ldr r1, [r1, #0x14]; blx r1`)
right after `operator new` and *before* `CTaskSimple::CTaskSimple()`; ours calls it after the base constructor, from
the inlined constructor's body.

**Try:** the call belongs to the argument at the call site, not to the constructor: `new
CTaskSimpleTriggerEvent(m_pEvent->Clone())` with a constructor that only stores the pointer
(`CTaskSimpleTriggerEvent::Clone`). Arguments are evaluated before the constructor (and its base) runs.
