# A later test of the same value keeps an `else if` from becoming a switch

Family: 4.2

**Symptom:** two `x == A` / `else if (x == B)` tests of one value come out reordered (`cmp B; b.eq; cmp A; b.ne`), and
the second arm stays a branch where the original has `fcsel`s in the block after `cmp A`.

**Try:** SimplifyCFG only folds a test into its predecessor's when each `icmp` has one use. A later `x == A` that EarlyCSE
merges with the first gives it a second use, the fold doesn't happen, and the arm becomes selects. Write the later test
with the same predicate: `if (!(AudioEvent == 149 || AudioEvent == 152))`, not `AudioEvent != 149 && AudioEvent != 152`,
in `CAEWeaponAudioEntity::PlayGunSounds` (the column of the `else if`'s condition and the two arms' lines confirm the
`else if`). Both armv7 and arm64 match with it.
