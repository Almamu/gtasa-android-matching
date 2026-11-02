# Only some of a loop's invariant loads hoisted: a `while` loop with the flag first

Family: 4.5

**Symptom:** ours hoists all eight loads of an array the loop body compares against out of the loop (spilling them),
the original only three, loading the rest in the loop; the loop's count test and the flag test share one line
with two columns, and the counter's increment is a statement of its own on a later line.

**Try:** a `for` loop with `if (flag) return x;` at the end of its body is a `while` loop with the flag in its
condition. `CPopCycle::PickPedMIToStreamInForCurrentZone`: `while ((!bHappy) && Tries < GetNumPedsInGroup(...))`
with `Tries++;` as the body's last statement (line 869) and `if (bHappy) return MI;` after the loop matched; the
flag test's column (848:20) is the `&&` after the parenthesised `(!bHappy)`.
