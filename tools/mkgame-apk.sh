#!/usr/bin/env bash
# Turn the player's own copy of the game into the modding-enabled one (task T067): their APK with the Android game
# builds' libGTASA.so (make game ARCH=armv7 and ARCH=arm64) in place of the original's, aligned and signed with a key
# made on this machine. Nothing is downloaded and no game file leaves the machine; the result stays under build/.
#
#   nix-shell nix/android-emu.nix --run 'tools/mkgame-apk.sh gtasa-v2.10.apk build/game'
#     -> build/game/gtasa-mods.apk
#
# The APK must be v2.10's (its two libGTASA.so are checked by sha256). Re-signing changes the app's signature: a
# phone with the store's version must uninstall it first, and Android deletes the app's data then (docs/modding.md:
# back up the saves). The key is ~/.config/gtasa-mods/key.jks, made on first use with keytool, its password in
# key.pass next to it; keep both, or later builds can't update an installed one.
set -euo pipefail

apk=${1:?usage: tools/mkgame-apk.sh PLAYER.apk BUILD_DIR}
build=${2:-build/game}
out=$build/gtasa-mods.apk
# v2.10's libraries (the files the matching builds are compared with)
want_armv7=798751ae5cc0f3b7a65f63b70e23879bc1d4c6c28af914f539fcb47ee553adb7
want_arm64=12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11

for tool in zipalign apksigner keytool python3; do
  command -v $tool >/dev/null || { echo "tools/mkgame-apk.sh: no $tool: run it in nix-shell nix/android-emu.nix" >&2; exit 2; }
done
for abi in armv7 arm64; do
  [[ -f $build/$abi/libGTASA.so ]] || { echo "tools/mkgame-apk.sh: no $build/$abi/libGTASA.so: make game ARCH=$abi" >&2; exit 2; }
done

work=$(mktemp -d "$build/apk.XXXXXX")
trap 'rm -rf "$work"' EXIT

# the APK without its old signature, the two libraries replaced; refused if they aren't v2.10's
python3 - "$apk" "$work/unsigned.apk" "$build/armv7/libGTASA.so" "$build/arm64/libGTASA.so" "$want_armv7" "$want_arm64" <<'PY'
import hashlib, sys, zipfile
src, dst, armv7, arm64, want_armv7, want_arm64 = sys.argv[1:]
libs = {"lib/armeabi-v7a/libGTASA.so": (armv7, want_armv7), "lib/arm64-v8a/libGTASA.so": (arm64, want_arm64)}
with zipfile.ZipFile(src) as z_in, zipfile.ZipFile(dst, "w") as z_out:
    names = set(z_in.namelist())
    for name, (_, want) in libs.items():
        if name not in names or hashlib.sha256(z_in.read(name)).hexdigest() != want:
            sys.exit(f"tools/mkgame-apk.sh: {src} isn't v2.10's APK ({name} differs)")
    for info in z_in.infolist():
        # the old signature goes: apksigner writes a new one
        if info.filename.startswith("META-INF/") and info.filename.upper().endswith((".SF", ".RSA", ".DSA", ".EC", "MANIFEST.MF")):
            continue
        if info.filename in libs:
            with open(libs[info.filename][0], "rb") as f:
                z_out.writestr(info, f.read(), compress_type=zipfile.ZIP_DEFLATED)
        else:
            z_out.writestr(info, z_in.read(info.filename), compress_type=info.compress_type)
PY

keys=$HOME/.config/gtasa-mods
if [[ ! -f $keys/key.jks ]]; then
  mkdir -p "$keys"
  chmod 700 "$keys"
  (umask 077; head -c 24 /dev/urandom | base64 > "$keys/key.pass")
  keytool -genkeypair -keystore "$keys/key.jks" -alias gtasa-mods -keyalg RSA -keysize 2048 -validity 10000 \
    -storepass:file "$keys/key.pass" -keypass:file "$keys/key.pass" -dname "CN=gtasa-mods (local build)" >/dev/null
  echo "made a signing key: $keys/key.jks (keep it and key.pass)"
fi

zipalign -p -f 4 "$work/unsigned.apk" "$work/aligned.apk"
apksigner sign --ks "$keys/key.jks" --ks-pass "file:$keys/key.pass" --out "$out" "$work/aligned.apk"
apksigner verify "$out"
echo "wrote $out"
