**Symptom:** the original loads a string's address from the literal pool (`ldr rN, [pc, #..]; add rN, pc`, a
`.rodata` string), ours has `adr` (the string promoted into the function's literal pool), or the reverse.

**Try:** clang's ARM constant promotion only moves a string into a function's pool when that function is its only
user in the unit. If the original keeps it in `.rodata`, another function of the unit uses it too: write that one
(`FEC_QUE` in `CMenuManager::DrawContollerScreenExtraText` matched once `DrawControllerBound` was in the file).
