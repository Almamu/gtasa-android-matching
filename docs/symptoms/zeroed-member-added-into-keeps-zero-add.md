# A zeroed member added into keeps a `+ 0.0`

Family: 4.6

**Symptom:** a member vector is zeroed (`strd r3, r3, [r0, #0x24]; str r3, [r0, #0x2c]`), then each case of a switch
stores only one or two of its components, each as `vadd.f32 sN, sN, s(0.0)` after the real computation
(`vldr s6, =0.0; vadd.f32 s6, s0, s6`). Ours, written as vector arithmetic with constant axes
(`m_entityOffset = right * (a) + forward * (b)` with `right(1, 0, 0)`, `forward(0, 1, 0)`), multiplies by `0.0` and
stores all three components, 20 bytes longer.

**Try:** add into the zeroed member component by component: `m_entityOffset.x += bBoxMin.x-m_bbOffset;
m_entityOffset.y += bBoxMax.y*0.5f;` (without `nsz` clang can fold neither `0 * a` nor `0 + a`, only `1 * a`).
`CTaskGangHassleVehicle::CalcTargetOffset`: the line table's columns (`-` at 32, `m_bbOffset` at 33) gave
`m_entityOffset.x += ` at two tabs. Its `forward`/`right` locals are in the DWARF but unused (no location).
