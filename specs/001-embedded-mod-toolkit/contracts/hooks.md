# Contract: hook points, interface version 1

Each row becomes a line of `toolkit/hooks.csv`. Kinds: `observe` (before/after callbacks), `replaceable` (also one
replacement) `event` (calls the mod's event export, [mod-abi.md](mod-abi.md)) and `internal` (the toolkit's own, not visible to
mods; none in version 1, kept for toolkit-only hooks).

**Arguments**: a hook passes its game function's arguments to mods as fixed-width values. A pointer to a game object
in a pool (a ped, a vehicle, an object) is passed as that object's handle, the same handle the interface uses
everywhere; `this` too. Integers and floats pass as `i32`/`f32`. A replacement returns its result the same way (a
handle becomes the object again, after validation). A function with any other pointer argument isn't a hook point
until the interface has a handle for that kind of thing.

 Mechanism is per platform (research R4): `wrap` where every caller
is in another object, verified by a tool on each build; `patch` otherwise.

| Hook id | Game function | Kind | Mechanism (Linux i686, from the prototype) |
|---|---|---|---|
| `game.init` | `CGame::InitialiseCoreDataAfterRW` | observe | wrap (verified) |
| `game.process` | `CGame::Process` | observe | wrap (verified) |
| `event.new_game` | the function the title menu's new-game item calls (DWARF name, research R12) | event | to check |
| `event.render` | the frame's last 2D drawing step, after the HUD and menus, on every screen (DWARF name) | event: after the original returns, each mod's `on_render` in load order, then the toolkit's notices | to check |

More version-1 hooks, including the first replaceable ones, are chosen during implementation: candidates are
functions with one clear meaning a mod would replace (e.g. a damage calculation, a spawn decision). Each needs its
mechanism checked on every playable platform before it is listed (FR-017), and replaceable ones a test pair of
conflicting mods (SC-010).
