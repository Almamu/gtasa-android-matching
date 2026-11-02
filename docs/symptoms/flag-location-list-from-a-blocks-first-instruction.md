# A flag's location list starts its value at a block's first instruction

Family: 4.11

**Symptom:** `tools/dwcmp.py --loclists` shows a flag as `=0 =1` in the original (the `=1` range starting at the
first instruction of the block that sets it) but `const=0` in ours: the block sets the flag after another statement
and the flag's later uses are threaded away, so our `dbg.value(true)` is dropped.

**Try:** set the flag first in the block. In `CWeather::Update` (#1087) the building branch's
`bFadeIn = false; bFadeOut = true;` before `fFadeSpeed = ...InsideBuildingFadeSpeed;` (line 635, the third of the
block) gave the original's list, with the same code.
