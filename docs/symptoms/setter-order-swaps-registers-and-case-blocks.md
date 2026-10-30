# Two setters in the wrong order swap registers and reorder a switch's case blocks

Family: 4.3

**Symptom:** a function of the right size where two float registers are swapped throughout (`s16`/`s18`), the
switch's case blocks are laid out in another order and one tail is duplicated, while the instructions are the same.

**Try:** swap two independent member stores or setter calls in every case. `CAEVehicleAudioEntity::
RequestNewPlayerCarEngineSound` went from no match to a match only by calling `SetEmittedVolume` before
`SetRelativeFrequency` in its five cases (the inlined setters store in reverse order), and
`UpdateVehicleEngineSound` needed the other order so its copy inlined into `StartVehicleEngineSound` stores as the
original does. `ProcessNitro`: `m_bNitroOnLastFrame = FALSE;` before `m_CurrentNitroRatio = -1.0f;` in the `else`
let the two stores of the flag merge on one `strb.w r0, [r4, #off]` instead of keeping its address in a register.
