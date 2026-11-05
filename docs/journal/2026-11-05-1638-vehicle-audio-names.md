# Vehicle and audio names (#1652, #1653, #1660, #1506, #1507, #1509)

**Done**: DWARF names for literals that the earlier bank/slot and audio-event passes left. Automobile.cpp's and
Bike.cpp's speech contexts (`CONTEXT_GLOBAL_CRASH_CAR`/`_BIKE`/`_GENERIC`, `CAR_HIT_PED`, `CAR_CRASH`, `CAR_FIRE`,
`BLOCKED`) and `MISSION_VEHICLE`. Vehicle.cpp's `STATUS_PLAYER_REMOTE` (8). AEScriptAudioEntity.cpp's garage-door,
explosion and ped-crunch events. AEVehicleAudioEntity.cpp's `AUDIO_EVENT_START_ENGINE` and `_NITRO_IGNITION`.
AudioEngine.cpp's loading-tune and entry-exit door events.

**Learned**: earlier passes named only the audio entities' own `AddAudioEvent` calls in vehicle units, so `Say()`
contexts and the script/engine entities' events were still literals.

**Next**: Heli.cpp's `STATUS_PLAYER_REMOTE` literals are in zsrv's open #2194; vehicle model indices wait for the
model ID decision.
