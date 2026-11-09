# Quickstart: validating the Embedded Mod Toolkit

Run guide for the end-to-end checks. Commands are the planned ones ([plan.md](plan.md)); interfaces are in
[contracts/](contracts/). You need your own copy of the game (APK and OBBs); nothing here ships game files.

## 0. The matching builds are untouched (every change)

```sh
direnv exec . make                 # → build/libGTASA.so: identical to the original
direnv exec . make ARCH=arm64      # → identical to the original
git diff --stat origin/main -- src  # → empty for toolkit-only changes
```

## 1. Build the SDK and the test mods (once, any machine)

```sh
nix-shell toolkit/sdk/shell.nix --run toolkit/sdk/build-mods.sh   # → build/mods/{examples,tests}/*.gtamod
sha256sum build/mods/examples/hello.gtamod                       # note it: the same file goes everywhere
```

## 2. Host tests (no game needed)

```sh
cmake -S toolkit/host -B build/toolkit-host -G Ninja && ninja -C build/toolkit-host
build/toolkit-host/mods_host run build/mods/tests 900      # or: ctest --test-dir build/toolkit-host
for set in build/mods/sets/*/; do build/toolkit/mods_host run "$set" 300; done
```

Expected: working mods log every 300 frames; each broken mod (garbage file, missing import, disallowed feature,
trap, out-of-bounds, endless loop, file escape attempts) is refused or disabled with its reason, and each set
(duplicate ids, each conflict case with its own `order.cfg`) gives its own `expect`; exit status 0.

## 3. Linux game build (i686; x86-64 once the port compiles)

```sh
nix-shell port/linux/shell.nix --run 'cmake -S port/linux -B build/linux-mods -G Ninja -DGTASA_MODS=ON && ninja -C build/linux-mods'
# unattended runs go on a virtual X server with software GL, not your display or GPU (SDL's offscreen driver still
# renders on the GPU through EGL)
nix-shell -p xorg.xorgserver --run 'Xvfb :99 -screen 0 1280x720x24 -nolisten tcp' &
env -u WAYLAND_DISPLAY DISPLAY=:99 SDL_VIDEODRIVER=x11 LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe \
  GTASA_DATA=$PWD/gamedata GTASA_MODS_DIR=build/mods/tests GTASA_MODS_TEST=newgame build/linux-mods/gtasa
# or, with GTASA_DATA set to the data directory's absolute path:
ninja -C build/linux-mods mods-test
```

Expected: the game starts a new game unattended, runs the test mods for their frame count, prints each mod's
verdict and exits 0. With `-DGTASA_MODS=OFF` the executable is byte-identical to a build without the toolkit.

## 4. Android game builds

```sh
direnv exec . make game ARCH=armv7     # → build/game/armv7/libGTASA.so
direnv exec . make game ARCH=arm64     # → build/game/arm64/libGTASA.so
tools/mkgame-apk.sh gtasa-v2.10.apk build/game  # → build/game/gtasa-mods.apk, signed with your local key
adb install build/game/gtasa-mods.apk
adb push build/mods/examples/hello.gtamod <the game's user area>/mods/
```

Expected: the game's log (`adb logcat`) shows `hello: loaded` and, in a game, the frame and health line every 300
frames, on an armv7 and an arm64 device. Same `hello.gtamod` checksum as step 1.

Unattended, in the emulator (research R15; run locally, the CI can't):

```sh
tools/android-emu.sh --abi armeabi-v7a build/game/gtasa-mods.apk build/mods/tests
tools/android-emu.sh --abi arm64-v8a   build/game/gtasa-mods.apk build/mods/tests
```

Expected: one verdict line per test mod, as on Linux, and exit status 0.

## 5. Cross-platform comparison (SC-001)

Run the test set with `GTASA_MODS_TEST=newgame` on every playable game build and compare each mod's verdict lines:
they must be identical (game-float readings within the test mods' tolerances, research R14).

## 6. Performance (SC-004)

Run the same unattended game with and without `build/mods/examples` on each platform's reference device; mean frame
time with mods is under 1.02× without.
