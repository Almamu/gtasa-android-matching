# Stacked empty labels are dropped after lone ones

Family: 4.1

**Symptom:** a switch's literal pool says its case list has the last few cases moved, in reverse, into one slot
(`46, 50, 49, 48, 47, 101, 45, 27`), while the very last case sits in another slot further down (`38, 51, 41`). With
`SwitchInst::removeCase` moving the list's last case into each dropped label's slot, front to back, no single set of
empty labels gives that: the slot further down would take a case before the earlier one does. In the line-table order
the code (and the schedule of some cases) matches, only the pool differs.

**Try:** two kinds of empty labels, which SimplifyCFG drops at different times. A lone `case 39: break;` goes straight
to the switch's exit, the default, and is dropped on SimplifyCFG's first visit of the switch, taking the last case.
Stacked labels (`case 21: case 22: ... case 26: break;`) share an empty block of their own, which is only folded into
the exit when SimplifyCFG reaches it; the next visit of the switch drops them, each slot taking the list's last case
by then. `CAEFrontendAudioEntity::AddAudioEvent` (#1191): `case 39: break;` between 38 and 41 (lines 589-593 fit it
exactly) and the six stacked labels after case 46 (lines 315-328 hold no code). Six separate `case 2x: break;` labels
didn't match. The final case list is in `-S -emit-llvm`'s `switch`; `-Xclang -disable-llvm-passes` shows where each
label points before SimplifyCFG.
