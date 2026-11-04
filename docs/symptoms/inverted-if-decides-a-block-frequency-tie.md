# The arms of an `if` the other way round decide a block layout tie

Family: 4.2

**Symptom:** every instruction matches but blocks sit elsewhere: an `&&` chain or its fail block out of line, or two
out-of-line blocks swapped. `!prof` sweeps on the test's branches give erratic results (weights 12, 15-18 of 32 match
on arm64; 12-14, 18, 21, 22, 24-29 on armv7, no pattern), and the two architectures want the same branch's
probability moved in opposite directions. That means an exact frequency tie, decided by rounding, not a wrong
probability.

**Try:** swap the arms of the enclosing `if` (`if (a == 0.0f) { fail } else { work }` for `if (a != 0.0f) { work } else
{ fail }`). The probabilities are the same but the successors swap, and that alone settled the tie on both builds:
`CRunningScript::ProcessCommands1400To1499`'s case 1456 needed no `!prof` and lost its `(bool)!` FAKEMATCH (#1015).
The mechanism is **unconfirmed** (BFI's mass distribution takes each successor's share in order, so a likely cause;
verify with `-debug-only=block-freq` in `tools/cc-debug.sh`). The line table fits: the fail arm's four lines come
straight after the `if`, before the first statement of the work arm. Check both architectures: armv7 alone can be
fooled by a workaround, and arm64 showed this one was wrong.
