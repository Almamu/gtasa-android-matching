# Contract: the mod ABI (interface version 1)

What a mod imports from the game and exports to it. The SDK's `gta_mod.h` declares exactly this. Every value is
`i32`, `i64`, `f32` or `f64`; pointers are offsets into the mod's own memory (32-bit WebAssembly); strings are
(pointer, length) pairs of UTF-8, not NUL-terminated. Byte order: little-endian everywhere.

## Rules (all versions)

- Functions are imported from module `gta`. A function, once released in version N, never changes signature or
  meaning and is never removed (FR-011).
- A call with an invalid handle, out-of-range pointer or bad argument returns an error code (`< 0` for `i32`
  results, `-1.0` for health-like `f32`s, documented per function) and never traps the game.
- Result codes: `0` ok, `-1` invalid handle, `-2` bad argument, `-3` not permitted, `-4` limit reached,
  `-5` would block (try next frame), `-6` not found, `-7` no space.

## Exports (game calls the mod)

| Export | Signature | When |
|---|---|---|
| `on_init` | `() -> i32` | once after load; non-zero disables the mod |
| `on_frame` | `() -> void` | after `game.process` every frame |
| `on_render` | `() -> void` | event `event.render`: every frame, at the end of the frame's drawing, wherever the game is (title menu, menus, in a game); the only place `draw_text` works |
| `on_new_game` | `() -> void` | event `event.new_game`: a new game has started, before its first frame |
| `on_net_resolved` | `(i32 c, i32 result) -> void` | a `net_connect`'s name lookup finished (`0` or an error code) |
| `on_net_connected` | `(i32 c) -> void` | a connection is ready: TCP opened, UDP's peer set (after its lookup) |
| `on_net_incoming` | `(i32 l) -> void` | a listener has a connection waiting for `net_accept` |
| `on_net_closed` | `(i32 c, i32 reason) -> void` | a connection closed (`0` by the peer, or an error code) |
| `hook_<id>_before` / `_after` | per hook | observers (manifest `observes`) |
| `hook_<id>` | per hook | the replacement (manifest `replaces`) |

Hook export names: a hook id's `.` becomes `_` (`game.process` → `hook_game_process_before`), so every export
name is a C identifier. Hook ids use lowercase letters, digits, `_` and `.`, never end in `before` or `after`, and no
two ids in the hook table differ only in `.` against `_` (`genhooks.py` refuses such rows), so no two exports can
share a name. The SDK's `GTA_HOOK_BEFORE(game_process)` and similar macros spell
them.

Events: each event is its own export with its own fixed arguments, never a generic event with untyped values.
A mod exports only the events it wants; a missing export means the mod doesn't receive that event. Toolkit events
(network) are delivered once per frame, before `on_frame`, in the order they happened. Later interface versions add
events as new exports.

## Imports, version 1 (first release)

Logging and time: `log(ptr, len)`, `frame_counter() -> i32`, `time_ms() -> i32` (game time).

Game classes, through handles (research R17): a handle gives access to what its game class already has. Each
exposed member of a class is one import, named after the class and member as `src/` and the DWARF name them:
`<Class>::<method>` for a method, `<Class>::<field>.get` / `.set` for a field, with the handle as the first
argument (`this`). A member a pool class inherits is listed under that class (`CVehicle::GetPosition`, which is
`CPlaceable`'s): a handle names an object in one pool, so the import's class says which. Free game functions (finding the player's ped, creating a vehicle the way the scripts
do) are imports named after the function. Arguments and results convert as hook arguments do
([hooks.md](hooks.md)): pool objects as handles, integers and floats as `i32`/`f32`, a vector-like value as an
out-pointer of `f32`s; a member whose type has no conversion isn't exposed. Every setter and method call checks its
arguments against the row's check (`-2`) before touching the game. The exposed members are listed in
`toolkit/api/classes.csv`, add-only like every import; version 1 lists what the first test mods need: the player's
ped, a ped's health, position and vehicle, a vehicle's health and position, creating and removing a vehicle, the
player's money, and the peds near a point. The SDK gives C functions (`gta_<Class>_<member>`) and C++ classes
(`gta::<Class>` wrapping a handle, with the members as methods).

Toolkit helpers (the toolkit's own functions over the game's world, built from its pools, not game functions; their
names are the toolkit's): `peds_near(x, y, z, radius, out_ptr, max) -> i32`: the handles of up to `max` live peds
within `radius` metres of the point, the player among them, nearest first and equal distances by handle (so the
order is the same on every platform), written to `out`; returns how many, or `-2` (`radius` not in (0, 1000], `max`
not in [0, 256], `out` outside the mod's memory). Example: `toolkit/sdk/examples/peds_near/`.

Drawing (from `on_render` only, research R16):
`draw_text(x, y, size, rgba, ptr, len) -> i32`: `x`, `y` and `size` are `f32` fractions of the screen's height
(`0,0` top left; `x` may exceed 1 on wide screens: `screen_aspect() -> f32` gives the width), `rgba` an `i32` colour
`0xRRGGBBAA`. The text is drawn at once, on top of the game, the HUD and any menu, with the game's own font and text
drawing (names from `src/`'s DWARF); it shows for that frame, so a mod's `on_render` draws it every frame it wants
it. Called from any other callback, `draw_text` returns `-3` and draws nothing. Text is ASCII; other bytes are drawn as `?`. At most 64 calls per `on_render`
(`-4` past it).

Files (research R8): `file_open(area, path_ptr, path_len, mode) -> i32`, `file_read(f, ptr, len) -> i32`,
`file_write(f, ptr, len) -> i32`, `file_size(f) -> i32`, `file_seek(f, pos) -> i32`, `file_close(f) -> i32`;
`area`: 0 `pkg`, 1 `game`, 2 `data`; `mode`: 0 read, 1 write (create or truncate), 2 append, the last two in
`data` only (`-3` elsewhere). A data file is written in order: `file_seek` works on files open for reading (`-3` on
one open for writing), `file_read` on a file open for writing and `file_write` on one open for reading are `-3`. The
data area holds at most 16 MiB (`-7`); a mod has at most 16 files open (`-4`).

Network (research R9; `-3` until permitted): `net_connect(host_ptr, host_len, port, kind) -> i32`,
`net_listen(port, kind) -> i32`, `net_accept(l) -> i32`, `net_send(c, ptr, len) -> i32`,
`net_recv(c, ptr, len) -> i32`, `net_close(c) -> i32`; `kind`: 0 TCP, 1 UDP. Never block: `-5` when not ready.
A UDP listener (`net_listen(port, 1)`) has no peer addresses in this version: it receives from anyone, and its
`net_send` goes to the last sender it received from (`-5` before the first). `net_accept` is TCP's only.

The list of version-1 functions is fixed when version 1 is released; until then this table is the plan, and the
exact game functions behind each are chosen from `src/` names during implementation (Principle IV). Hook ids for
version 1 are in [hooks.md](hooks.md).
