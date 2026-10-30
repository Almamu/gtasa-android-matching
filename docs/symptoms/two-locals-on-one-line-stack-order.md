# Two locals declared on one line in the other order

Family: 4.9

**Symptom:** a function matches except for its stack frame: the original's `sub sp` is 8 bytes larger and two address-taken
locals sit the other way round (ours `vRelativePosition` at `sp+0xc` and `vAudioZoneCentre` at `sp`, the original
`sp+4` and `sp+0x10`); every access differs only in its offset.

**Try:** swap them in their declaration: `CVector vAudioZoneCentre, vRelativePosition;` instead of
`CVector vRelativePosition, vAudioZoneCentre;`. The frame grew to the original's size and the offsets matched. The
DWARF can't tell the two apart (both are declared on one line, and its variable order follows the first
`DBG_VALUE`, the same either way). `CAEAmbienceTrackManager::UpdateAmbienceTrackAndVolume`.
