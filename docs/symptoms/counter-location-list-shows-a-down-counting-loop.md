# A counter's location list shows a down-counting loop

Family: 4.11

**Symptom:** the code matches, but `tools/dwcmp.py --loclists` flags a loop counter: the original's starts in the
register (then the stack slot) that holds the loop's bound, such as `count - 1`. Ours is `const=0`. LSR rewrote the
loop's induction variables, so the counter's only remaining location is its initial value, and it shows where the
loop started.

**Try:** count down from that value: `for (n = count - 1; n > 0; n--)` in place of `for (n = 0; n != count - 1; n++)`.
Check which operator the line table's column fits. `_rxSelectionSort` (p2resort.cpp, #1023) matched with every
location list this way; its earlier `!=` form was a FAKEMATCH.
