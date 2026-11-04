# `!x` on a 16-bit value against `x == 0`: where the zero extension is made

Family: 4.7

**Symptom:** a function tests a `UInt16` parameter and later stores or indexes with it. The original extends it again
at the later use (`and w8, w21, #0xffff` at that statement's line) and keeps the raw value in a callee-saved register;
ours extends it once at the test (`and w24, w5, #0xffff; cbz w24`) and keeps the extended copy. armv7 matches either
way.

**Try:** `if (!x)` instead of `if (x == 0)`. `== 0` promotes `x` to `int`, and GVN shares that `zext` with the later
use; `!x` compares the `i16` directly, so the later use makes its own. `CAEStaticChannel::SetAudioBuffer`
(`if (!SampleRate) return false;`).
