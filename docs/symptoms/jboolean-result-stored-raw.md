# A jboolean result stored raw

Family: 4.8

**Symptom:** the original stores a JNI call's result (`CallBooleanMethod`) to memory exactly as returned, while ours
normalises it to 0/1 first (`cmp r0, #0; it ne; movne r0, #1`), or the reverse.

**Try:** look at the type the value passes through. A `bool` local or return value normalises it. A `jboolean`
local doesn't normalise it but gets zero-extended. An `int` local (`int ret = env->CallBooleanMethod(...)`) stores
the raw register. In `ANDSystem.cpp` and `war_media.cpp` the stored flags only matched as `int`; functions that
return `bool` (`WarBilling_InitBilling`) do the `movne`.
