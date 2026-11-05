# arm64 tbnz on a bool8 means one shared test

Family: 4.8

**Symptom:** `tbnz wN, #0` where ours has `cbnz wN` on an `unsigned char` flag kept in a register, with the same
instructions otherwise, or a `mov wN, wzr` more or less. The original has an `i1` phi: Jump Threading rebuilds a
compare that it threads and is still used later as `phi i1`. `CMenuManager::ProcessFileActions`'s `found_pack`.

**Try:** every test of the flag has to be the same compare at SROA's end, so that EarlyCSE leaves one `icmp ne i8 %x,
0`: spell them all `flag`, none `flag == true` (`zext` and `icmp eq`), and keep it from being inverted: `(flag ||
x == 0)`, not `(flag || !x)`, which SimplifyCFG turns into `and (icmp eq %flag, 0), (icmp ne %x, 0)` with a new compare.
Check by hand-editing the optimised IR's phis to `i1` first.
