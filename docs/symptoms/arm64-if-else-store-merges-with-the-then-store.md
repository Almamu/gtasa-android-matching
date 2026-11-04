# An `else` store merges with the `then` branch's store

Family: 4.2

**Symptom:** several `case`s end in `Mission = MISSION_NONE; break;` for a null target; arm64 sends some of them to the
`strb wzr` block and others to a shared `strb w8` block (the null pointer's register reused as the 0) whose other
predecessors store other values; ours sends them all to one block (same instructions, other layout and branch targets,
`tools/idiff.py -b`).

**Try:** the cases whose null path joins the value-storing block were written `if (pTarget) { ...; if (...) Mission =
X; } else Mission = NONE; break;` (the columns show `if (pTarget)` without `!`): SimplifyCFG sinks the two stores of
that if/else into one `store phi` before the switch's tails merge. `CCarAI::UpdateCarAI` (the `*_FARAWAY` cases).
