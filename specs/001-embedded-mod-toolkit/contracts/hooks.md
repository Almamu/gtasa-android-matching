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
is in another object and no copy is inlined into its own object, verified by `tools/wrapcheck.py` on each build;
`patch` otherwise. A patch lives in `toolkit/patches/<source>.patch` and is applied to a copy of the unit at configure
time, only in game builds with the toolkit.

| Hook id | Game function | Kind | Mechanism (Linux i686, from the prototype) |
|---|---|---|---|
| `game.init` | `CGame::InitialiseCoreDataAfterRW` | observe | wrap (verified on Linux i686, Android armv7 and arm64) |
| `game.process` | `CGame::Process` | observe | wrap (verified on Linux i686, Android armv7 and arm64) |
| `event.new_game` | `Menu_NewGame` (`src/Code/FrontEnd/MobileMenuImpl.cpp`), which the title menu's new-game item calls (`StartGameScreen::OnNewGame`, `MobileMenu.cpp`) | event: after it returns, each mod's `on_new_game` | wrap (verified: both callers are in `MobileMenu.cpp`) |
| `event.render` | the end of the two frame loops, `Idle` (a game) and `FrontendIdle` (the title menu) in `src/Code/Core/Main.cpp`, just before each calls `DoRWStuffEndOfFrame`, after the HUD, menus, fade and font buffer; skipped while a loading screen is up (`CLoadingScreen::IsActive`) | event: each mod's `on_render` in load order, then the toolkit's notices and the font buffer (only when something was drawn) | patch (`toolkit/patches/Code/Core/Main.cpp.patch`). At first the call was at `DoRWStuffEndOfFrame`'s start, but its other callers (`TxdLoad.cpp`'s loading messages, `Menu_SwitchOnFromGame`) aren't frames. (A crash on Android first blamed on it was the emulator runs' leftover files: research R15.) |

| `player.set_wanted_level` | `CPlayerPed::SetWantedLevel(Int32)` (`src/Code/Peds/PlayerPed.cpp`): sets the player's wanted level (it calls `CWanted::SetWantedLevel`) | replaceable (`this:ped i32`, no result) | wrap (verified: every caller in another object, none inlined) |

More version-1 hooks are chosen during implementation: candidates are
functions with one clear meaning a mod would replace (e.g. a damage calculation, a spawn decision). Each needs its
mechanism checked on every playable platform before it is listed (FR-017), and replaceable ones a test pair of
conflicting mods (SC-010).
