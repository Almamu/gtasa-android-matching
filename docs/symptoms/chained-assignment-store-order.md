# Chained assignment sets store order

Family: 4.3

**Symptom:** two adjacent member stores come out in the other order (`strb [#0x3d4]` before `str [#0x3cc]`). The
original's line table has both stores on one line, the second store's column at a second `=` on that line.

**Try:** a chained assignment, `a = b = 0;`: `b` is stored first. `CRoadBlocks::CreateRoadBlockBetween2Points`
matched with `AutoPilot.CruiseSpeed = AutoPilot.ActualSpeed = 0;` (and `OldLane = NewLane = 0`). Unconfirmed
whether swapping two separate statements gives the same code (not tried).
