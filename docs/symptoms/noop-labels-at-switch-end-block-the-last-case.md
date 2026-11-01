# Empty cases don't fix a literal pool order because no-op labels sit at the switch's end

Family: 4.1

**Symptom:** two cases' literal pool entries come in the other order, the original's jump table sends a few values
to the default (removed cases), but empty `case V: break;` labels before the cases don't change anything. The
draft has a group of no-op labels (`case 1809: case 1810: ... return 0;`) written at the end of the switch.

**Try:** `SwitchInst::removeCase` moves the switch's *last* case into the dropped label's slot; with the no-op group
last, the case that moves is one of those labels, which shares its block with every other `return 0` and changes
nothing. Put the no-op labels in numeric order among the cases (as `script7.cpp`'s 1313-1317 are), so that the real
last case is the one that moves. `CRunningScript::ProcessCommands1800To1899` (#96): with the no-op labels in place,
an empty `case 1896: case 1897: break;` before 1898 (both go to the default in the original's table) moves 1899
ahead of 1898 in the case list and gives the original's pool order; either label alone does it.
