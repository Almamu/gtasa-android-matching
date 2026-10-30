# Switch table kept in .rodata by an inlined copy

Family: 4.10

**Symptom:** a switch's lookup table (values, not branch targets) is in `.rodata` in the original but in ours it's
promoted into the function's literal pool, or the other way round; the code around it is the same.

**Try:** another function of the unit inlines the same switch (an inline helper) and shares the table. Draft that
function too before measuring: `CCamera::GetArrPosForVehicleType` (inlined into three Camera.cpp functions) and
`CCamera::SetZoomValueFollowPedScript`/`SetZoomValueCamStringScript` only matched with their sharers in the file.
