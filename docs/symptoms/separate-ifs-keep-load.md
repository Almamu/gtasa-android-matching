**Symptom:** after a loop bounded by a member, the original reloads the member for the next loop (`ldrsb ... [r8, #0x1b]`),
where ours keeps the loop's last value in a register (`uxtb r0, r0`) and reloads only on one path. Between the two loops
sits an `if` with a nested `if`. clang's GVN reuses the value (load PRE) when the second loop's header has two
predecessors. With three, it can't.

**Try:** turn the nested `if` into two sequential `if`s, which gives the join three predecessors:
`if (version > 107) {...} if (version > 108) {...}` instead of `if (version > 107) { ...; if (version != 108) {...} }`
(`FxSystemBP_c::Load`).
