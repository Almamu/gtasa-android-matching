# Several case groups with the same body

Family: 4.1

**Symptom:** a `switch` that sets a local has four groups of `case` labels with the same body (`AttackingSoundID =
44; break;`). armv7 matches; on arm64 ours keeps one of the four blocks apart, tail-duplicated into the code after the
switch (`mov w22, #0x2c; fadd ...; cbnz ...`), 16 bytes longer, while the original has one block for the value.

**Try:** one group with all the labels. Where the group goes doesn't matter (at the first label's place or the
last's both match); the line table can't tell, as the case blocks are all line 0. `CAEPedAudioEntity::HandlePedHit`
(unconfirmed beyond the code: no line or DWARF evidence for the grouping).
