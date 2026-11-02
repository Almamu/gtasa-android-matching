# `x == false && y` against `y && !x`: the order of two inlined copies' pool entries

Family: 4.1

**Symptom:** an `else if` between two calls of the same inlined helper (`JumpToGenericMessageScreen(21, "FET_SG",
"FES_NIM")` / `"FES_CMP"`) builds the original's code but with the helpers' pool entries (`aScreens`) swapped; only
an odd spelling of one operand (`CGame::bMissionPackGame != 0`) swaps them back. The original's first test (of the
second variable, at the `&&`'s column, the other on line 0) doesn't say which operand was written first.

**Try:** the other operand first and the bool negated: `else if (CGame::bMissionPackGame && !found_pack)` matches
with any spelling of the first operand (truth test, `!= 0`, `> 0`); `found_pack == false && ...` needs the `!= 0`, and
`!found_pack && ...` doesn't match at all. The `&&` column (39) fits a 23-character first operand better than
`found_pack == false`. `CMenuManager::ProcessFileActions` (#702).
