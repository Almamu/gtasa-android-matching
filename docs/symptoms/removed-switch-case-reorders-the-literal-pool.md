# Literal pool in another order: a switch case removed early swaps the case list

Family: 4.1

**Symptom:** a function identical but for the order of its end-of-function literal pool (GOT entries and float
constants of one switch case come before another's in ours, after it in the original); `tools/idiff.py` says 1.000.

**Try:** instruction selection visits blocks in reverse post-order, so a switch's cases are selected last case
first, and constant pool entries are numbered in that order. SimplifyCFG's first run removes a case that only goes to
the default (`case X: break;`, which clang points straight at the switch's exit) with `SwitchInst::removeCase`, which
moves the LAST case into its slot. An empty case before the others in the source therefore moves the last case
group to the front. `CTaskSimpleSwim::ProcessControlInput`: `case SWIM_JUMP: break;` before `case SWIM_DIVE:`
(lines 1959-1963 hold no code) puts IDLE/BREAST/CRAWL first and matched the pool. Look for unexplained lines between
`switch (` and the first case's code.
