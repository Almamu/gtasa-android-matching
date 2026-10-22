**Symptom:** the original loads a string's address from the literal pool (`ldr rN, [pc, #..]; add rN, pc`, a
`.rodata` string), ours has `adr` (the string promoted into the function's literal pool), or the reverse.

**Try:** clang's ARM constant promotion only moves a string into a function's pool when that function is its only
user in the unit. If the original keeps it in `.rodata`, another function of the unit uses it too: write that one
(`FEC_QUE` in `CMenuManager::DrawContollerScreenExtraText` matched once `DrawControllerBound` was in the file).

The other user can be a header virtual the unit emits without calling it: `CTaskSimpleCower` and
`CTaskSimpleHandsUp` define every member on one header line (a macro), so each unit that constructs one also emits
their vtables, `Clone`s and `Serialize`s, which use "Cower" and "HandsUp" too. Their bodies made
`CTaskComplexReactToGunAimedAt::CreateSubTask` load the strings from `.rodata`.

