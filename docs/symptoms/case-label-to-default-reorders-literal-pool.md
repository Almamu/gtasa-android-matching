# Two switch cases' constants swapped in the literal pool

Family: 4.1

**Symptom:** same size and instructions, but two `vldr` constants that belong to different case groups of a
`switch` sit in the literal pool in the opposite order (`0.3` and `0.1` multipliers sunk into one `vmul`). The line
table puts the case groups in the order ours has, so permuting them (which also fixes it) contradicts it.

**Try:** an explicit case label on the default group (`case 8: default:`). SimplifyCFG removes a case that goes to
the default and moves the switch's last case into its slot, which changes the successor order, the reverse
post-order ISel visits blocks in, and so the order constants enter the pool (`CStats::UpdateSexAppealStat`: the
vehicle list values 0 and 8 aren't otherwise handled).
