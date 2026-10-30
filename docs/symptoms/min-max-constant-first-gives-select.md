# A float MIN/MAX clamp: argument order and constant type decide vmin, selects or branches

Family: 4.6

**Symptom:** the original clamps a float with `vcmpe` + `it`/`vmovgt` selects (a following `* k` folded into the
select), or with branches and a repeated test, where ours has `vmin.f32`/`vmax.f32` (or the other way
round).

**Try:** the macro's argument order and the constants' type, in `CAEVehicleAudioEntity`:
- `MIN(x, 1.0f)` and `if (x > 1.0f) x = 1.0f;` give `vmin`; `MIN(1.0f, x)` (constant first) gives a compare and
  select (`GetVehicleDriveWheelSkidValue`, `ProcessVehicleFlatTyre`, `ProcessDummyVehicleEngine`).
- `MAX(0.0f, MIN(1.0f, x))` in one statement gives independent select pairs (`ProcessPlayerVehicleEngine`'s speed
  ratio, `ProcessDummyHovercraft`'s yaw); `0.7f + 0.3f * MAX(0.0f, MIN(x, 1.0f))` gives `vmin` then a select
  (`ProcessDummyProp`).
- Double constants on a float, `MAX(0.0, MIN(1.0, x))`, give the original's branches with a double merge and `vcvt`
  (`ProcessPlayerVehicleEngine`'s revs ratio); they also keep a select from becoming `vmin` (the bicycle functions).
- A macro around an expression with a call or a product evaluates it twice: `MAX(0.0f, MIN(expr, K))` as one
  statement gives branches with a repeated test (`RequestNewPlayerCarEngineSound`), and `MIN(1.0f - Dot(...), 1.0f)`
  hides the min from InstCombine (a following multiply is folded into a select). Computing the value into a local
  first keeps `vmin` (`ProcessBoatEngine`).
