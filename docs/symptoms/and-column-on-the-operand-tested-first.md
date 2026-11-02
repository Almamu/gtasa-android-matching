# The `&&` column on the operand tested first, the left operand at its own column

Family: 4.11

**Symptom:** an `if (a && b)` inside an `else if` is merged with the `else if`'s test into one `or`, with the
distance test hoisted above the status test, where the original tests the status first and then the two compares
apart; every order and nesting of the conditions gives ours.

**Try:** read both compares' columns: in `FxSystem_c::Update` (line 964) the compare the original evaluates first,
`prevDistToCam >= cullDist`, carries column 31 and the other, `m_distToCam < cullDist`, has its load and compare at
column 8, the condition's start. Column 31 is the `&&` after a 22-character left operand, so the source is
`m_distToCam < cullDist && prevDistToCam >= cullDist`: the left operand is the one at the start column, even though
clang tests the right one first. Written that way the block with the load stays apart and the function matched.
