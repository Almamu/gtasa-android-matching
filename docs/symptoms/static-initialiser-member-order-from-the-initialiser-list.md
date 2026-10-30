# Static initialiser member order from the initialiser list

Family: 4.3

**Symptom:** a unit's `_GLOBAL__sub_I_*` has the same stores as the original's but in a different order. Small
zeroing stores also merge into other pairs: `strh [#0x34]` + `strb [#0x36]` in the original, `strb [#0x34]` +
`strh [#0x35]` in ours.

**Try:** read the inlined constructor's lines with `tools/lines.py`. In `ButtonContainer<N>` (`LIBInput.cpp`) every
member store was on the constructor's own line, and each array clear was on a line of its own after it. That is an
initialiser list (stores in declaration order) followed by one loop per array, not assignments in the body or a
single loop clearing both arrays. With that shape the whole 680-byte initialiser of `OSWrapperInt.cpp` matched.
