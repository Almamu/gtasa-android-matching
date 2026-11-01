# An empty case label sets the spill choices

Family: 4.1

**Symptom:** a function is a few bytes over with the same instructions and the same GOT loads; only the register
allocation differs: one long-lived value stays in a low register (and is copied out of it around a short use) where
the original spills it, which shifts every spill slot. The regalloc trace (`tools/cc-debug.sh ... -mllvm
-debug-only=regalloc`) shows greedy splitting that value into the register instead of spilling it. Branch weights
from IR surgery get the size but not the bytes.

**Try:** an empty `case 0: break;` (or another empty label) before the switch's first real case. It gives the switch
one more successor to the exit, which changes the block frequencies, the spill weights and greedy's choices across the
whole function, not just near the switch. The line table says when: count the lines between the `switch` and the
first case's first statement, and compare with another switch of the same shape in the function (in
`CWaterLevel::TestLineAgainstWater` the outer switch's pQ is two lines further from its `switch` than the inner
switch's). A `default: break;` doesn't do it (it adds no successor).
