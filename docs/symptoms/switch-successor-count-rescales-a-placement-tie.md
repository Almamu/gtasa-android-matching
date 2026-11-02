# The switch's successor count rescales a placement tie elsewhere

Family: 4.1

**Symptom:** A block that two predecessors branch to is laid out after the wrong one, far from any switch. The
`-debug-only=block-placement` trace shows "non-cold CFG conflict" on the edge the original takes, and the two sides
of the conflict test (`freq(Pred->Succ) * 0.8 >= freq(BB->Succ) * 0.2`) are equal in integers: an exact tie in
real numbers that the integer frequencies' rounding decides. Term orders and `&&`/`||` shapes don't move it. The
integer frequencies are the float ones scaled so that the rarest block of the function gets 8 (`block-freq`'s
listing), and the rarest block sits in a switch case further down.

**Try:** Change the switch's number of successors without changing its code: a case value whose body is the same as
`default`'s can lose its label (it then goes to default). With no profile, each case label and the default get an
equal share, so a case's frequency is 1/N of the switch's, which rescales every integer frequency and so the
rounding of the tie. `CTaskSimpleGangDriveBy::ProcessPed` (#1261): with all of 2-5 labelled beside 0, 1, 6, 7 and
default (9 successors) AimGun followed the flag test; leaving one of 2-5 to default (8) or only one labelled (6)
matches, 7 doesn't. To check that a tie is the problem first, round-trip the IR and add `!prof` branch weights to one
of the two edges (49:51 was enough here).
