# The shared return block is placed elsewhere: check the condition's polarity first

Family: 4.2

**Symptom:** after a two-term test, the original falls into the shared `movs r0, #0; pop` block and branches to the
next test; ours if-converts the second term (`ittt ne; ...; cmpne`) and branches to a return block at the end of
the function. Swapping the `&&` operands or IR branch weights moves the block but leaves the if-conversion.

**Try:** read the branch targets before the layout: in `CRenderer::SetupEntityVisibility` (Renderer.cpp) the
original returns when the entity is *not* in the current area *and is* a vehicle (`cmp r0, #2; bne next`, then the
return), while the draft had `!pEntity->GetIsTypeVehicle()`. With the condition fixed the whole function matched.
The same function had two more slips the line table showed: `else if(pEntity->m_nFlags.bDontStream)` (condition at
column 10 with one tab, so an `else if` chained to the model-type tests) and `GetBaseVehicleType() !=
VEHICLE_TYPE_BOAT` (`cmp r0, #5; bne store`).
