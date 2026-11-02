# A call's coerced small-struct arguments in a loop come out in the wrong order: count the quick-path allocas

Family: 4.9

**Symptom:** a call in a loop passes several 2-byte structs by value (ARM coerces each to `[1 x i32]` through a
temporary whose upper half is undef, so each argument register is loop-carried: `bfc`/`bic` + `orr` every
iteration), and two of those registers are swapped against the original's, turning a 16-bit `orr` into a 32-bit
one or back. IR surgery that reorders the loop header's phis of the coerce temporaries (`tmpN.sroa.0.0`) fixes it.
The phis' order decides where their preheader IMPLICIT_DEFs and latch copies go. A later phi gets a shorter live
range, and greedy allocates global ranges longest first.

**Cause:** mem2reg's processing order (`mem2reg-phi-order.md`). SROA hands mem2reg every promotable alloca from the
last created to the first. mem2reg removes each quick-path one (a single store that dominates its loads, or every
use in one block) by moving the list's *last* entry into its slot. So each quick-path alloca created *after* the
loop (code below it) pulls an entry from the front of the function, and each non-quick one created *before* the loop
stops a chain of pulls. When the code after the loop has more quick-path allocas than the code before it has
non-quick ones, mem2reg pulls the loop's coerce temporaries from the back of its list, last argument first.
Otherwise it reaches them in place, first argument last. The two counts are the function's whole alloca
population, so *dead code* counts too. Each by-value 2-byte struct argument is a quick-path `agg.tmp` plus a
non-quick coerce temporary (it is loaded before it's stored). A local assigned twice is non-quick, and a local
assigned once is quick, even if it's never read.

**Try:** count both sides with a simulation (2026-11-02: a script that reads `-print-after-all`'s SROA input and
output, rebuilds mem2reg's list in reverse entry-block order and applies its quick-path rules; it reproduced every
phi block of the function). Then look for code the original has and the draft lacks:
`CCarCtrl::SteerAICarWithPhysicsFollowPath_Racing` (carctrl.cpp, #83) was 5 short. The DWARF lists `OldDirX`..`NewDirY`
with no location, and inlined `FindLinkPointer` calls sit on lines that have no rows of their own (8281, 8284, three
lines apart like `SteerAICarWithPhysicsFollowPath`'s `OldDirX`/`NewDirX`). The racing function computes the
directions as the other one does and never uses them, twice: at the top and again after the node advance. That
gives 4 extra coerce temporaries plus 4 locals that are no longer quick (each assigned twice). Writing both made the
function match, and the unit with it. (An earlier note here said no alloca population could change the order; that
came from a miscount.)
