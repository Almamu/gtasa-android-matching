# Early exits branch to another copy of the return

Family: 4.1

**Symptom:** a function with early exits (`if (x) { ... }` around everything) and a final `switch` whose cases are
one store each: the code is the same, but the early exits (`beq.w`) and an earlier switch's range check (`bhi`)
branch to the `pop` after one case's store in the original and to the `pop` after another case's store in ours. The
other cases end in duplicated `pop`s in both. Nesting versus early returns changes nothing.

**Try:** reorder the cases of the last switch: the case written last falls through into the shared return block, so
the original's return follows the case it lists last. In `CControllerConfigManager::UpdateJoyInConfigMenus_ButtonDown`
and `_ButtonUp` the `else` switch had to list `case 1` last (written `4, 3, 2, 1`, like the function's first switch,
which counts down from 16); the `if` arm's switch order doesn't matter there. Generate one file per order of the two
small switches (576 for 4 + 4 cases) and run `tools/funcdiff.py -f` on each in parallel.
