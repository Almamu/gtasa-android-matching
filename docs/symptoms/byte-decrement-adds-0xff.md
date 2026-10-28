# Byte decrement as adds #0xff

Family: 4.7

**Symptom:** a byte field is decremented with `adds r1, #0xff` before its `strb` in the original, where ours has
`subs r1, #1`; everything around it matches.

**Try:** write the decrement as `x -= 1` instead of `x--` (`CPlayerPed::ProcessControl`'s `m_nDrunkenness`).
