# A constant's register stands in for a variable on one path

Family: 4.9

**Symptom:** the original uses a register that holds a constant (`vldr s24, =0.0`) as a variable's value on one
path into a join, where ours keeps the variable's own register (or its other value) on that path; the registers of
the constant and the variable look swapped around it.

**Try:** the source probably assigns that constant to the variable in that arm (a reset the draft lacks), a logic
slip worth fixing for the port. `CBike::ProcessRiderAnims`: on the "player with a passenger" path the lean-forward
blend used `fReqLeanFwd`'s value 0.0; adding `fReqLeanFwd = 0.0f;` to the `if (!bIsPlayer || pPassengers[0])` arm
(the line table puts that arm, lines 5720-5725, before line 5727's `else if (fReqLeanFwd > -1.0f)`) matched it.
