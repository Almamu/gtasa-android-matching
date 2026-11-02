# An inline call between a store and a compare lets InstCombine narrow the compare

Family: 4.7

**Symptom:** A compare of two `uint16` fields after one was just updated (`m_speedBurstTime += ...; ...;
if (m_speedBurstTime >= m_speedBurstLength)`) comes out as `cmp length, time` with `ls` in ours and `cmp time,
length` with `hs` on the truncated i32 (`uxth`) in the original. `-print-after-all` shows ours as `icmp ult i16`
of two reloads from InstCombine on: the first EarlyCSE (before inlining) couldn't forward the store to the compare's
load past a call to `CMaths::Max` in between, so both operands were `zext` of `i16` loads and InstCombine narrowed
the compare. `tools/dwcmp.py` lists that `CMaths::Max` as an inlined call only ours has.

**Try:** The `MAX` macro (no call): EarlyCSE forwards the stored value, the `zext(trunc)` becomes an `and`, and the
compare stays i32 in the original's order. `WaterCreature_c::Update`'s speed burst (#239); its other `Min`/`Max`/`Abs`
were macros too.
