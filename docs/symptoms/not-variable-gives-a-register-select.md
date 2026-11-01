# `if (!x) x = 1;` and `if (x == 0) x = 1;` select differently: a register 1 shared with another constant

Family: 4.9

**Symptom:** after `x++`, the original resets `x` with `moveq rX, rY` where rY holds another variable's constant 1
(`length = 1`), and that `mov rY, #1` sits between two tests that ours if-converts into one (`itt ne; ldrne; cmpne`);
ours has `moveq.w rX, #1` and materialises the other 1 later in each path.

**Try:** `if (!x)` instead of `if (x == 0)`: clang emits it as `icmp ne` with the branches swapped, so SimplifyCFG's
select is `select (x != 0), x, 1`; ARM's `MOVCC` then ties the constant (a `t2MOVi 1` that MachineCSE shares with the
dominating `length = 1`, which branch folding later hoists between the tests) and the two-address pass commutes it to
`moveq x, rY`. `RpTriStripMeshQuick` (bameshop.cpp): the column of the `moveq` is the condition's start, which both
spellings give.
