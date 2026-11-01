# Two exclusive `if`s where the original jumps straight to the latch after the first

Family: 4.2

**Symptom:** a loop body tests two mutually exclusive conditions, each guarding a call. After the first body the
original branches to the loop latch; ours evaluates the second condition again (its compares were computed before
the first branch and kept live), so the loop needs more registers and comes out bigger (36 bytes in
`CStreaming::StreamZoneModels`). The second condition's columns match the first one's text shifted right by five.

**Try:** `else if`: the five columns are `else `. `StreamZoneModels` (#65): `if ((Index == OldInMemory1 || Index ==
OldInMemory2) && !(Index == NewInMemory1 || Index == NewInMemory2)) { SetModelIsDeletable(...); ... } else if
((Index == NewInMemory1 || ...) && !(...)) RequestModel(...);` (the `||` at column 34 on line 5614, at 39 on 5619).
