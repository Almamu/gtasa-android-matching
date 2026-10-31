# A call reached from both sides of an `||` test

Family: 4.2

**Symptom:** a filter like `A == B || (B < 0 && f())` is a few instructions longer than the original, with the
call laid out differently. In the original, `A == B` branches straight to the call and `B < 0` falls into it
(`cmp; beq call; cmp #-1; bgt skip; call: bl f`), so the call runs on both paths.

**Try:** read the branch targets, not the source's intent: the original is `(A == B || B < 0) && f()`. Script command
1854 (`CRunningScript::ProcessCommands1800To1899`) matched with `(GetModelIndex() == ScriptParams[4] ||
ScriptParams[4] < 0) && CanBeDeleted()`; the draft's grouping had kept the case 10 bytes long for two sessions.
