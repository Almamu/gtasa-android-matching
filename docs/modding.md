# Writing mods

A mod is one WebAssembly file that runs in every game build: Android armv7 and arm64, the Linux port, and the PC port
once it plays. You build it once and the same file works everywhere; you never build one per platform. The game
loads it at startup and calls the functions it defines. It reaches the game only through the game's interface,
listed in [modding-api.md](modding-api.md): it can't touch the game's memory, your files or the network any other way.

This guide takes you from nothing to a running mod. The design behind it is in
`specs/001-embedded-mod-toolkit/` (the contract is `contracts/mod-abi.md`).

## 1. Get the kit

You need the repository and Nix. The kit's shell has clang 21 (with its WebAssembly target), its linker and Python:

```sh
nix-shell toolkit/sdk/shell.nix
```

Everything below runs in that shell.

## 2. Your first mod

Copy the template somewhere and give it a name:

```sh
cp -r toolkit/sdk/template ~/mods/my_mod
```

It has two files. `mod.toml`, the manifest:

```toml
id = my_mod
name = My mod
version = 0.1
api_version = 1
```

And `main.c`:

```c
#include "gta_mod.h"

int32_t on_init(void)
{
    gta_log_str("my mod: loaded");
    return 0; /* anything else disables the mod */
}

void on_frame(void)
{
    /* every game frame */
}
```

Build it:

```sh
toolkit/sdk/build-mods.sh --mod ~/mods/my_mod --out ~/mods/out
```

That writes `~/mods/out/my_mod.gtamod`, the file you publish. Try it without the game first (section 7), then in
the game (section 8).

As a fuller example, here is `toolkit/sdk/examples/hello`, which logs the player's health every 300 frames:

```c
#include "gta_mod.h"

static int32_t frames_seen;

int32_t on_init(void)
{
    gta_log_str("hello: loaded");
    return 0;
}

void on_frame(void)
{
    char line[96];
    int32_t pos = 0;

    if (++frames_seen % 300)
        return;
    gta_put_str(line, sizeof(line), &pos, "hello: frame ");
    gta_put_int(line, sizeof(line), &pos, gta_frame_counter());
    gta_put_str(line, sizeof(line), &pos, ", health ");
    gta_put_float1(line, sizeof(line), &pos, gta_CPed_m_nHealth_get(gta_FindPlayerPed()));
    gta_log(line, pos);
}
```

A mod has no C library: no `printf`, no `malloc`. `gta_mod.h` has small helpers (`gta_put_str`, `gta_put_int`,
`gta_put_float1`, `gta_log_str`) to build log lines in a buffer.

## 3. The manifest

`mod.toml` is one `key = value` per line (`#` starts a comment). The kit writes it into the module, so the mod is
still one file.

| Key | Required | Rule |
|---|---|---|
| `id` | yes | 1–32 characters, `a-z 0-9 _ -`; unique among installed mods (a second mod with the same id is refused) |
| `name` | yes | at most 64 bytes of UTF-8: what the player sees |
| `version` | yes | at most 16 bytes |
| `api_version` | yes | the interface version the mod needs: `1` today. A game with an older interface refuses the mod, saying which version it needs and which the game has |
| `observes` | no | hooks the mod watches, comma-separated (section 6) |
| `replaces` | no | hooks the mod replaces, `hook:optional` or `hook:required`, comma-separated (section 6) |
| `permissions` | no | `network`: the mod asks for the network; the player still has to allow it (section 5) |

Anything else in the file (an unknown key, a field over its limit) stops the build: the game would refuse the mod
anyway.

## 4. What the game calls

Define any of these and the game calls it; leave one out and it doesn't. A wrong signature refuses the mod at load,
naming the function.

| Function | When |
|---|---|
| `int32_t on_init(void)` | once, after loading, before the game's first frame. Return non-zero to disable the mod |
| `void on_frame(void)` | every game frame, after the game's own update. Not on the title menu |
| `void on_render(void)` | every frame at the end of drawing, wherever the game is (title menu, menus, a game): the only place drawing works |
| `void on_new_game(void)` | a new game was started |
| `hook_<id>_before` / `_after`, `hook_<id>` | the hooks it observes or replaces (section 6) |

## 5. What a mod can call

The full list, with each function's arguments, results and error codes, is [modding-api.md](modding-api.md),
generated from `gta_mod.h`. The groups:

- **Log and time**: `gta_log` (one line, prefixed with the mod's id, at most 20 lines a second after a burst of
  100), `gta_frame_counter`, `gta_time_ms`.
- **Game objects through handles.** A handle is the game's own script reference for a ped or a vehicle: a 32-bit
  number, never a pointer. Every call checks it, and a removed object's handle is refused (`-1`). Each member is
  named as the game's code names it: `gta_CPed_m_nHealth_get(handle)`, `gta_CPed_GetPosition(handle, out)`,
  `gta_COMMAND_CREATE_CAR(model, x, y, z)`. In C++, `gta_mod.hpp` wraps them: `gta::CPed(handle).m_nHealth_get()`.
  A handle names an object in one pool (peds, vehicles), so a ped's members take a ped's handle: the same number can
  be a live ped and a live vehicle at once. Keep handles only as long as you need them: a slot reused 128 times
  gives an old handle back to a new object, as in the game's own scripts.
- **The toolkit's helpers**, its own functions over the game: `gta_peds_near(x, y, z, radius, out, max)` lists the
  peds around a point, nearest first. `toolkit/sdk/examples/peds_near` shows it with drawing.
- **Drawing**: `gta_draw_text(x, y, size, rgba, text, len)` from `on_render` only. Positions and sizes are fractions
  of the screen's height (`0, 0` top left; the right edge is at `gta_screen_aspect()`), so text lands in the same
  place at every resolution. Text shows for that frame: draw it every frame you want it. At most 64 calls per
  `on_render`; letters outside ASCII show as `?`.
- **Files**, in three areas: the mod's own package (`GTA_AREA_PKG`, read only: the files of its `data/` folder), the
  game's data (`GTA_AREA_GAME`, read only), and the mod's own data area (`GTA_AREA_DATA`: read, write, append; kept
  between sessions; 16 MiB). At most 16 files open at once.
- **The network**, for a mod whose manifest says `permissions = network` and that the player has allowed: TCP and UDP
  connections and listeners (`gta_net_connect`, `gta_net_listen`, `gta_net_accept`, `gta_net_send`, `gta_net_recv`,
  `gta_net_close`), at most 8 at once. Nothing waits: a call that can't go ahead yet is `-5`, and the game tells you
  when things happen through `on_net_resolved`, `on_net_connected`, `on_net_incoming` and `on_net_closed`, called
  before `on_frame`. A UDP listener's sends go to whoever it last received from. `toolkit/sdk/tests/sets/net_echo`
  is a client and a server.

  The player allows it with a line `<mod id> network` in `permissions.cfg` in the mods folder. Until then every
  network call is `-3`, the mod runs without it, and the game shows a line saying the mod waits for network
  permission and that an allowed mod can send and receive anything, anywhere.

Errors are negative numbers: `-1` invalid handle, `-2` bad argument, `-3` not permitted, `-4` limit reached, `-6` not
found, `-7` no space. A pointer you pass is checked against your mod's memory: a bad one is `-2`, never a crash.

### Paths

The same rules on every platform, so a mod can't work on one and fail on another: relative, `/` between folders,
ASCII letters, digits and `_ - .`; no empty, `.` or `..` parts; no part ending in `.`; at most 128 bytes. Letter case
doesn't matter (`DATA.TXT` and `data.txt` are one file). Anything else is `-2`.

### Shipping data with a mod

Put files in a `data/` folder next to `mod.toml`; the kit packs them into the `.gtamod`, and the mod reads them as
`GTA_AREA_PKG` paths without the `data/`: `data/text/greeting.txt` is `"text/greeting.txt"`. Name them in lowercase.

## 6. Hooks: watching and replacing the game

A hook is a point where the game calls into mods. [modding-api.md](modding-api.md) and
`specs/001-embedded-mod-toolkit/contracts/hooks.md` list them; version 1 has `game.process` (every game frame) and
`player.set_wanted_level` (the player's wanted level being set), among others.

- **Watch** a hook: list it under `observes`, and define `hook_<id>_before` and/or `hook_<id>_after`, with the
  hook's arguments. In a hook's id `.` becomes `_`; the macros spell it:

  ```c
  GTA_HOOK_BEFORE(player_set_wanted_level) void before_wanted(gta_handle_t player, int32_t level) { ... }
  ```

  Any number of mods can watch a hook; they run in load order.
- **Replace** a replaceable hook: list it under `replaces` and define `hook_<id>` (`GTA_HOOK_REPLACE`). Your function
  runs instead of the game's. If it fails, your mod is disabled and the game's own runs again.
- **Conflicts.** Only one mod can replace a hook. When several want the same one, the first in load order gets it;
  the others load without that replacement (`optional`) or are refused (`required`). The log says who got it. The
  load order is the order of `mods/order.cfg` (one mod id per line), then the other mods by file name. Watching
  never conflicts.

## 7. Testing without the game

`mods_host` runs mods with the game stubbed: a fake player, a few fake peds and vehicles, frames, the title menu
and a new game.

```sh
cmake -S toolkit/host -B build/toolkit-host -G Ninja && ninja -C build/toolkit-host
build/toolkit-host/mods_host run ~/mods/out 900
```

It runs the title menu for 60 frames, starts a new game, runs 900 game frames, and prints your mod's log. Put a
`<name>.expect` file next to the mod to check what happened (`toolkit/sdk/tests/README.md` has the format):

```text
loaded
log: my mod: loaded
```

## 8. In the game

The game loads mods from the `mods` folder in its user area:

- the Linux port: `$XDG_DATA_HOME/gtasa/mods/` (usually `~/.local/share/gtasa/mods/`);
- Android: `Android/data/com.rockstargames.gtasa/files/mods/` on the phone's storage (section 10).

Copy the `.gtamod` there and start the game; its log says `mods: my_mod: loaded (...)`, or why a mod was refused or
disabled. The Linux port's log is its terminal output. A mod's data area is `mods/<id>/` in the same place.

For tests, `GTASA_MODS_DIR=<folder>` loads the mods from another folder, and `GTASA_MODS_TEST=newgame` runs the game
unattended (title menu, a new game, `GTASA_MODS_TEST_FRAMES` frames, the `.expect` checks, then exits with 0 or 1).

## 9. What a mod can't do

- **Language features**: the kit pins the WebAssembly features (`toolkit/sdk/build-mods.sh`: what clang 21 uses by
  default); a module using others (SIMD, threads, exceptions...) is refused at load, naming the feature.
- **Crashing the game**: a trap or an out-of-bounds access disables your mod alone, with the reason in the log.
- **Hanging the game**: there are no instruction budgets in this build yet, so a mod that never returns hangs the
  game. Don't loop without an end.
- **The network without the player's say**: only a mod the player has allowed (section 5); on Android and Linux
  today, the PC port once it plays.
- **Platform-only features**: the interface has only what every platform has.

## 10. The modding-enabled game on Android

The Android game is your own copy with its two `libGTASA.so` replaced by ones built with the toolkit. You build it
from the repository and your APK; nothing of the game comes from the project, and the result stays on your machine.

**Before you start: back up your saves.** The new APK is signed with your own key, not Google Play's, so Android
only installs it after you uninstall the store's version, and uninstalling deletes the game's data, saves included
(copy them out of `Android/data/com.rockstargames.gtasa/files/` first). The OBB files go too: keep your copies.

1. Build the two game libraries (in the repository's shell, after `make` and `make ARCH=arm64` have built the matching
   builds once):

   ```sh
   direnv exec . make game ARCH=armv7
   direnv exec . make game ARCH=arm64
   ```

2. Put them into your APK and sign it (the first time this makes a key in `~/.config/gtasa-mods/`: keep `key.jks`
   and `key.pass`, or later builds can't update the installed one):

   ```sh
   nix-shell nix/android-emu.nix --run 'tools/mkgame-apk.sh gtasa-v2.10.apk build/game'
   ```

   It refuses an APK that isn't v2.10's, and writes `build/game/gtasa-mods.apk`.
3. Uninstall the store's version, then install the new one: `adb install build/game/gtasa-mods.apk` (or copy it to
   the phone and open it, allowing installs from that source).
4. Put the OBBs back in `Android/obb/com.rockstargames.gtasa/` on the phone's storage.
5. Start the game once (choose OFFLINE at the Social Club screen if you don't sign in), then copy `.gtamod` files to
   `Android/data/com.rockstargames.gtasa/files/mods/` and start it again.

The toolkit's log goes to the phone's log with the tag `gtasa-mods`: `adb logcat -s gtasa-mods` shows which mods
loaded, or why one was refused or disabled.

To try it without a phone, `tools/android-emu.sh` runs the game in Android's emulator with a folder of mods,
unattended (`nix-shell nix/android-emu.nix --run 'tools/android-emu.sh --abi armeabi-v7a build/game/gtasa-mods.apk
build/mods/tests'`); it needs KVM.

## 11. Things to know

- The game's font has no `_`: text with one shows a space there.
