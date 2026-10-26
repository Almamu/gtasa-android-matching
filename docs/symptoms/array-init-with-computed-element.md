**Symptom:** the original stores a local array's constant elements one by one (`strd r1, r1, [sp]`, `str r1, [sp, #8]`)
and the computed one last; ours copies the whole constant array from the literal pool (`vld1`/`vst1`) and then
overwrites one element.

**Try:** put the computed element in the initialiser (`float ambient[4] = {1.0f, 1.0f, 1.0f, cond ? f() : 1.0f};`)
instead of initialising all constants and assigning it afterwards (`EmuShader::Select`).
