# arm64: an inlined parameter's location on a mask means the inline assigns to it

Family: 4.4

**Symptom:** `tools/dwcmp.py --inlined` reports `inl!  CWorld::GetRepeatSector@900,907: x`, original `w9`, ours `-`:
the parameter's location starts right after an `and w9, w15, #0xf`. The inline's rows span several lines (`324:8`,
`327:9`, `327:29`, `327:33`), where ours is a one-line `return`.

**Try:** rebuild the body from the columns: `x = x & 15;` (the `&` at column 8) and `return ms_aRepeatSectors[x + y *
16];` (`+` at 29, `*` at 33). Same bytes on both architectures, but the debug value then matches. An inline's own
lines are in `tools/lines.py --cols` even for a one-liner of ours. `CWorld::GetRepeatSector`, `GetSector` (#1861).
