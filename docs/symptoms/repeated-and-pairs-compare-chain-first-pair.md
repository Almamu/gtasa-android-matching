# One field tested in each `&&` pair: SimplifyCFG builds the compare chain

Family: 4.2

**Symptom:** a test like `voice == A || voice == B || voice == C` (or a conditional expression) gives
nearly the original but not quite. The original has one load of the field, a `cmp`/`cmpne` chain on it and one test of
a second field. Only the first compare carries a real line and column; the rest are on line 0. The first compare's
constant isn't necessarily the source's first: SimplifyCFG merges the pairs into one chain and reorders it.

**Try:** write the test as repeated pairs, `(voice == A && type == 3) || (voice == B && type == 3) || ...`, and try
every order of the pairs. Only the order with the right *first* pair matches, and the first compare takes that
pair's `&&` column. The order of the pairs after it can't be told apart (their compares are on line 0 on both
builds). `CAEPedSpeechAudioEntity::GetCurrentCJMood` (#533): pairs 26, 32, 37 match on armv7 and arm64, while
`(voice == ... || ...) && type == 3` and `type == 3 && (...)` miss on both.
