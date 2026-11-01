# Layout ties far away flip with an `&&` term order that leaves the same instructions

Family: 4.2

**Symptom:** a function is a few bytes short with every instruction present (`tools/idiff.py -m` shows only moved
blocks, a rotated loop, a branch with its successors swapped), and IR surgery finds several unrelated branches whose
12:20 weight each give the original's layout. A `1001:1000` weight on the branch into the function's rarest block
fixes it too: the ties hang on the integer block frequencies, which BlockFrequencyInfo scales so that the rarest
block is 8 (`-mllvm -debug-only=block-freq` prints `float-to-int: min = ..., factor = ...` for each function), so any
change to the CFG's weights anywhere can flip them.

**Try:** the order of side-effect-free `&&` terms in a condition whose code doesn't change: jump threading and
SimplifyCFG build other blocks with other weights from it, so the frequencies round differently. Count each term's
columns (`tools/lines.py --cols`: the first `&&`'s column is the first term's length from the condition's start).
`CPed::ProcessEntityCollision`'s fall-damage `else if(!GetWasStanding() && pAnim && ...)` (first `&&` at 3905:30,
17 columns in): with `pAnim` first, the instructions are the same but the blocked-position loop rotates the other way
and the GetIsStuck test's successors swap (12 bytes). Compiling with `tools/cc-debug.sh` takes seconds, so many
source variants can be measured quickly.
