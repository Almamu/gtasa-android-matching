# An `&&` range test whose then-block becomes a select

Family: 4.2

**Symptom:** `if ((c >= 'a') && (c <= 'z')) *dest = (GxtChar)(c - 32); else *dest = c;` on a 16-bit `c`. The
original keeps a branch (`cmp #0x19; it ls; uxtahls`), with the test's `sub`, `uxth` and `cmp` all on the `&&`'s
column. Ours gives the same `sub` and `uxth` on that column but a select (`cmp #0x1a; it lo; addlo`), 2 bytes shorter.

**Try:** the mechanism, for whoever finds the source: with `&&`, EarlyCSE gives the then-block's `zext` of `c` to the
condition's (in the block before), so the then-block is one `add` and SimplifyCFG's `SpeculativelyExecuteBB`
(one instruction at most) turns it into a select. A form whose test drops the `zext` first keeps the then-block at
two instructions and the branch: `(GxtChar)(c - 'a') <= 'z' - 'a'` (all on the cast's column) or a bitwise `&` of
the two compares (the `cmp` then takes the condition's first column). `GxtCharMakeUpperCase` (#465) still has the
cast as a FAKEMATCH: neither puts all four instructions on the `&&`'s column as the original does.
