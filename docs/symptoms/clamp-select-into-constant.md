**Symptom:** a value is increased and clamped to a maximum. The original loads the maximum into the result register
and moves the new value in when it's below (`vldr s16, max; vcmpe s0, s16; it lt; vmovlt s16, s0`); ours computes
into the result register and moves the maximum in (`vmovgt`/`vmovge`), or uses `vmin`.

**Try:** test the new value before assigning it: `if (a + d < max) a += d; else a = max;`
(`CObject::ProcessTrainCrossingBehaviour`). `if (a > max)`, `>=`, `!(a < max)`, ternaries and `CMaths::Min` all differ.
