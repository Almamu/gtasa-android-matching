# A test written after an if/else, not inside one arm, when its column matches the outer if

Family: 4.2

**Symptom:** a register or phi-copy order differs on one path (two `mov #-1` the other way round on the cop path of
`CPopulation::AddToPopulation`), and dwcmp shows a local with a register on one side only (`NumPedsInGroup` with an
extra `=1` entry in ours) or parameters with locations only in ours (`fMinRadClose` in `d15` after the `+=`).

**Try:** compare the columns of the tests: a test whose column equals the outer `if`'s (one tab less than the
arm's statements) sits after the join, not at the end of the `else` arm. `AddToPopulation`'s gang tests (lines 1407
and 1431, both `&&` at column 35 while the else arm's statements are a tab deeper) come after the cop/civilian
if/else, so the cop path goes through them too (jump threading then duplicates them away); the radius adds work on
copies (`float fMinR = fMinRad;` ... `fMinR += 30.0f;`), which is what leaves the parameters without a location
after the adds. Moving the two tests out of the arm fixed the phi order GVN's load forwarding had produced.
