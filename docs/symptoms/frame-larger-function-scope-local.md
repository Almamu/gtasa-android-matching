**Symptom:** the stack frame is a few bytes bigger than the original's (`sub sp, #0xd8` against `#0xd0`) and the
locals sit at other offsets; the original gives two locals of different blocks the same slot.

**Try:** declare the local in the block that uses it. A function-scope variable lives through the whole function, so
it can't share a slot with a temporary of another block. `CPointLights::RenderFogEffect`'s `GroundZ` (only used by the
point-light case) shares its slot with the spotlight's `CVector` temporary once it is declared in that case; declaring
`ScaleX, ScaleY` after the inner `CVector FogPos` then gave the original's slot order.
