# Fallback lookups written as sequential ifs, not nested

Family: 4.2

**Symptom:** a chain of "try A, else B, else C" lookups is the original's size but one load (here the second
candidate's blend amount) is scheduled on the other side of a constant load; the original's second test has its
branch at function depth in the line table (`if (` at column 5 with one tab), while the draft nests it in the
first test's block.

**Try:** two ifs at the same depth, `if (!p || p->x < k) p = B; if (!p || p->x < k) p = C;`, instead of nesting the
second inside the first (`CTaskSimpleJump::StartLaunchAnim`, lines 2022/2024). Read the depth off the branch column
(`tools/lines.py --cols`).
