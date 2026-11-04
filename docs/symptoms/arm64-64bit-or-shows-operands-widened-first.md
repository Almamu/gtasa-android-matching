# arm64's 64-bit `orr` (or `add`) of an id shows each operand cast before the operation

Family: 4.7

**Symptom:** a value passed as a pointer-wide integer (`u_native`) is built with `orr x0, x22, x8, lsl #16` in the
original, where ours builds it in 32 bits and widens it after (`orr w8, w22, w8, lsl #16`, `sxtw x0, w8`); armv7
matches either way.

**Try:** cast each operand to the wide type before the operation, not the result:
`C3dMarkers::PlaceMarkerSet((u_native)nTrace | ((u_native)ms_RadarTrace[nTrace].ReferenceIndex << 16), ...)` in
`CRadar::Draw3dMarkers` (`Radar.cpp`). The spelling of the casts is unconfirmed (the line table's column, 1618:37,
doesn't pin it down); an `int32` `+` instead of `|` doesn't give it and breaks armv7.
