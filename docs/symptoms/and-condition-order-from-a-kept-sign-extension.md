# An `&&`'s conditions the other way round from their branches

Family: 4.2

**Symptom:** On arm64 a short parameter is tested through a sign-extended copy kept in a register (`sxth w21, w19`
between the first `cmp` and its `b.lt`, then `tbz w21, #3`, and the copy is stored later), where ours tests `w19` and
sign-extends at the later use. Everything after it shifts by a register. armv7 ties it. The line table gives the
order away: the first branch's column is the start of the condition, and the second test's column fits the *first*
operand's position (`CAEAudioHardware::PlaySound`'s `ands` at column 17 of `if (SoundFlags & 8 ...`).

**Try:** Write the conditions in the other order, `if ((SoundFlags & 8) && StartOffsetMs > 0)`. The first operand's
sext is then in the block that dominates the later use, so EarlyCSE shares it and InstCombine can't narrow the `and`;
SimplifyCFG folds both tests into an `and i1`, and code generation splits that into two branches, with the compare
first.
