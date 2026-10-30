# A compare chain on one value in an order that isn't the source's or the value order

Family: 4.1

**Symptom:** an `if`/`else if` chain on one loaded value (`AnimGroup`) compares `24`, then `15`, then `16` (with a
second test), and the arm for `15` has line 0. Ours, written in that order, compares `15` first (SimplifyCFG turns
the chain into a switch and the lowering reorders it), or comes out 4 bytes long.

**Try:** the arms that share a body are written separately, so they merge (line 0), and the first test in the source
isn't the first compare: `if (ag == 15) RF; else if (ag == 24) LF; else if (m_iTargetDoor == CAR_DOOR_RF && ag == 16)
RF;` matched `CTaskComplexCarSlowBeDraggedOutAndStandUp::CreateSubTask` (the first `if`'s line carries the `24`
compare). Try each value first, and the door test on either side of the `&&`.
