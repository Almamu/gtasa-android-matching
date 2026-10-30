# A path reaches a test the source skips

Family: 4.2

**Symptom:** the block layout differs, and the function is a few bytes short. Following the branches shows a path in
the original that runs a test our source puts out of its reach, or skips one ours runs. In
`CMenuManager::DrawControllerBound` the `OptionToDisplay == -2` branch (draw `FEC_CMP`) falls into the
`OptionProcessing == ListSelection` test before `FET_EIG`. Our `else if` only reached that test for `-1`. The rest
of the `!= -1` branch jumps straight to the loop latch.

**Try:** trace the original's targets (`tools/anno.py`: which block each `b`/`bne` lands on, by line) for every
path into the test, and change the source's control flow to match. A condition the compiler can thread
(`(OptionToDisplay == -1 || OptionToDisplay == -2) && ...`), or a `continue` ending the branch that skips it,
fixed the whole layout there (ratio 0.72 to 0.87). Order and shape tweaks of the same structure changed nothing.
Before guessing at layout heuristics, check that the CFG is the same.
