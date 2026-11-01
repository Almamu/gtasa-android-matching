# A local's constant locations show which variable a statement sets and a loop counter's range

Family: 4.11

**Symptom:** bytes match or nearly match, but `tools/dwcmp.py --loclists` shows a bool whose original location list is
`=0 =1` where ours is `const=0` (never set), or a loop counter whose constant locations differ (`=5 =4` against our
`=3 =2`), or a local that starts as a constant where ours starts in a register.

**Try:** read where each constant range starts (`llvm-dwarfdump --name=MANGLED --show-children`, minus the function's
`low_pc`). In `SteerAICarWithPhysicsFollowPath_Racing` the `=1` of `bDontAccellerate` starts at the steering clamps and
the `=1` of `bTurningIsUrgent` right after the `DealWithBend_Racing` loop finds a bend, so the clamps set
`bDontAccellerate` (the flag the gas test reads) and the bend sets the other; the unrolled clip loop's counter holds 5
and 4, so it runs `for (C = 5; C >= 2; C--)` over `Links[C]`, not `C = 3..0` over `Links[C + 2]`. In
`TestCollisionBetween2MovingRects` `MinValN`/`MaxValN` are `=0`/`=1` from the first instruction of each axis (and the
DWARF lists them before `DistFromCentralLine`), so they are defaults set before it, and `MaxValN` never holds
`MinValN`'s register, so it isn't first copied from it. None of these moved bytes; they are logic and shape fixes.
