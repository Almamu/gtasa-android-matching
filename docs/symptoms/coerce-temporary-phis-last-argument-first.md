# A call's coerced small-struct arguments in a loop: their phis are always last argument first

Family: 4.9

**Symptom:** a call in a loop passes several 2-byte structs by value (ARM coerces each to `[1 x i32]` through a
temporary whose upper half is undef, so each argument register is loop-carried: `bfc`/`bic` + `orr` every
iteration), and two of those registers are swapped against the original's, changing a 16-bit `orr` into a 32-bit
one or back. IR surgery reordering the loop header's phis of the coerce temporaries (`tmpN.sroa.0.0`) fixes it.

**Cause:** the phis' order sets where their preheader IMPLICIT_DEFs and latch copies go, so each later phi's live
range is shorter and greedy (global ranges, longest first) allocates it later. clang creates a call's coerce
temporaries in argument order; SROA promotes them in its first batch, and mem2reg (see
`mem2reg-phi-order.md`) reaches them by pulling them from the back of its list, so their phis always come out last
argument first, whatever the function's other allocas: no local, temporary or declaration order changes their
relative order (`CCarCtrl::SteerAICarWithPhysicsFollowPath_Racing`, carctrl.cpp, 2026-11-02: it would take ~31
more phi-carrying allocas in front of them). Don't spend time on alloca populations for this; the original's order
must come from something else (unconfirmed what: a later pass that rebuilds the loop's phis).

**Try:** check with IR surgery which orders give the original's registers or size (round trip through
`tools/cc-debug.sh ... -S -emit-llvm -Xclang -emit-llvm-uselists` and `-x ir -Xclang -disable-llvm-optzns`; without
the use lists, or through `tools/cc.sh`, the round trip alone changes the code), and look at the loop's structure
rather than at locals.
