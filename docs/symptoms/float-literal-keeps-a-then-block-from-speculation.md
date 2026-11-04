# A float literal in an integer store keeps its then-block from being speculated

Family: 4.6

**Symptom:** a range test's then-block is a select in ours (`cmp #0x1a; addlo`) and a predicated add in the original
(`cmp #0x19; it ls; uxtahls`), with an `&&` test the line table confirms; every integer spelling of the store misses
(`docs/symptoms/range-test-zext-placement-decides-speculation.md`).

**Try:** a float operand in the store, `*dest = (GxtChar)(*src - 32.0f);` (`32.0` gives the same code). The
`uitofp`/`fadd`/`fptoui` chain stays in the then-block through every function pass (so SimplifyCFG doesn't speculate
it), and the late Float2Int pass turns it into `zext` + `add` there, so the branch survives into IfConversion. The
line table fits (the add carries the `-`'s column). `GxtCharMakeUpperCase` (#465); arm64 matches every form.
