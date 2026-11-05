# Task, savegame and entry-exit names (#1633, #1634, #1639, #1620, #1555)

**Done**: DWARF names for literals in five units under intent review. TaskAttack.cpp's chainsaw and swing audio
events (`AUDIO_EVENT_WEAPON_CHAINSAW_ACTIVE`/`_CUTTING`, `AUDIO_EVENT_PED_SWING`). TaskBasic.cpp's goggles sound
(`AUDIO_EVENT_WEAPON_FIRE`, 145) and `STATUS_PLAYER_DISABLED`. TaskCarUtils.cpp's created-by tests
(`MISSION_VEHICLE`, `RANDOM_VEHICLE`, `PARKED_VEHICLE`). savegame_overlay.cpp's `MISSION_VEHICLE` and
`STATUS_PLAYER_DISABLED`. entryexits.cpp's `MISSION_BRAIN_OBJECT`.

**Learned**: TaskBasic's "(name unconfirmed)" note for status 9 is out of date: `STATUS_PLAYER_DISABLED` is the
DWARF's name and is in Entity.h now.

**Next**: the rest of these intent reviews (unions, accessors, raw offsets) is not gone through.
