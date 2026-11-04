# 2026-11-04: the water creatures' ids and the vehicle anim offset types from the DWARF (#341)

**Done**

- `WaterCreatures.h` now has the DWARF's anonymous enum (`WaterCreatures.h:37`): `WC_FISH1` 0 to `WC_DOLPHIN` 6, then
  `MAX_WATER_CREATURE_MODELS`. It's the index into `WaterCreatureManager_c::ms_waterCreatureInfos`, whose size it
  now gives.
- `WaterCreatures.cpp`:
  - The jellyfish tests (`id == 3 || id == 4`, in `Init` and `Update`) are `WC_JELLYFISH1` / `WC_JELLYFISH2`.
  - `GetRandomWaterCreatureId` reads as the weighted pick it is: a fish 80% of the time (`WC_FISH1` up to
    `WC_JELLYFISH1`), a jellyfish 10%, the turtle 7%, the dolphin 3%. Enum arguments still pick
    `GetRandomNumberInRange`'s `int32` overload.
- `VehicleAnimGroupData.h` has the DWARF's anonymous enum (`VehicleAnimGroupData.h:41`): `ANIM_OFFSET_GET_IN_FRONT_DOOR`
  0 to `ANIM_OFFSET_JACKED_RHS` 6, then `MAX_ANIM_OFFSETS`. It sizes `m_offsets`, and `ComputeAnimDoorOffsets`' cases
  use it. Each case loads the matching animation (rear door for 1, window for 2, ...).
- Its other anonymous enum (`VehicleAnimGroupData.h:32`), `DOOR_TIME_OPEN_OUTSIDE` 0 to `DOOR_TIME_CLOSE_OUTSIDE` 3 then
  `MAX_DOOR_TIMES`, sizes `m_processDoorStartTimes` / `m_processDoorStopTimes` and bounds their copy loops.
- Checks: `make` is identical, and the format check passes.

**Learned**

- Nothing else in the chunk has a DWARF name:
  - Transmission.cpp's `nFasterCheat` is a plain `uint8` parameter.
  - VehicleAnimGroupData.cpp's `ComputeCriticalBlendTime` index (`k`) is a plain int.
  - WaterCreatures.cpp's `ObjectCreatedBy = 5` is the value `Object.h` calls `HAND_OBJECT`. That name is ours and
    unconfirmed, and it doesn't fit a fish, so it stays a number. The value has more users than hand objects.

**Next**

- `ComputeAnimDoorOffsets`' callers in TaskCarUtils.cpp (`2`, `0`) and TaskCarAccessories.cpp (`6`, `5`) pass offset
  types as numbers, and `ComputeProcessDoorTimes`' callers in Vehicle.cpp (`0`-`3`) and TaskCarAccessories.cpp (`0`)
  pass door time types. Name them with `ANIM_OFFSET_*` / `DOOR_TIME_*` in those units' naming chunks.
- About 180 DWARF enums still have no enumerator anywhere in `src/` (`RADAR_SPRITE_*`, `STAT_INC_*`, `OB_COL_*`,
  `BIG_MESSAGE_*`, `FO_FONT_STYLE_*`, `STRFLAG_*`, `DRIVINGMODE_*`, `WANDER_TYPE_*`, `TASK_CATEGORY_*`...). Listing
  the DWARF's enumeration types and checking their enumerators against `src/` finds them, and they're where most of
  the remaining naming work is.
