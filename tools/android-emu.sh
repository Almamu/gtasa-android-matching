#!/usr/bin/env bash
# The test mods in an Android game build, unattended, in the emulator (tasks T071, T073; research R15). Local only:
# the CI can't run it, so it isn't a merge requirement, and a pull request says whether it ran.
#
#   nix-shell nix/android-emu.nix --run 'tools/android-emu.sh --abi armeabi-v7a build/game/gtasa-mods.apk build/mods/tests'
#
# Makes an AVD under build/android-emu/ (once: API 30, x86-64, which runs ARM apps through its translation layer),
# boots it headless (KVM, SwiftShader), installs the APK for the ABI under test, pushes the player's OBBs (from
# data/oob/, never copied into the repository), the mods and mods/test.cfg (the test mode's settings: Android apps
# have no environment), starts the game, prints the toolkit's log (adb logcat -s gtasa-mods) until the test mode's
# verdict, shuts the emulator down and exits 0 if every expectation was met.
#
# Options: --abi armeabi-v7a|arm64-v8a, --frames N (game frames, default 300), --timeout SECONDS (default 900),
# --keep (leave the emulator running), --window (show it), --obbs DIR (the OBBs' folder, default data/oob/<package>).
set -euo pipefail
cd "$(dirname "$0")/.."

abi=armeabi-v7a frames=300 timeout=900 keep=0 window=0 obbs=
while [[ $# -gt 0 && $1 == --* ]]; do
  case $1 in
    --abi) abi=$2; shift ;;
    --frames) frames=$2; shift ;;
    --timeout) timeout=$2; shift ;;
    --keep) keep=1 ;;
    --window) window=1 ;;
    --obbs) obbs=$2; shift ;;
    *) echo "unknown option $1" >&2; exit 2 ;;
  esac
  shift
done
apk=${1:?usage: tools/android-emu.sh [--abi ABI] APK MODS_DIR}
mods=${2:?usage: tools/android-emu.sh [--abi ABI] APK MODS_DIR}
package=com.rockstargames.gtasa
obbs=${obbs:-data/oob/$package}

[[ -e /dev/kvm ]] || { echo "tools/android-emu.sh: no /dev/kvm: the emulator needs KVM" >&2; exit 2; }
for tool in adb emulator avdmanager; do
  command -v $tool >/dev/null || { echo "tools/android-emu.sh: no $tool: run it in nix-shell nix/android-emu.nix" >&2; exit 2; }
done
ls "$obbs"/main.*.obb "$obbs"/patch.*.obb >/dev/null 2>&1 ||
  { echo "tools/android-emu.sh: the game's OBBs aren't in $obbs (your own copy of the game)" >&2; exit 2; }

home=$PWD/build/android-emu
export ANDROID_AVD_HOME=$home/avd ANDROID_USER_HOME=$home/user ANDROID_EMULATOR_HOME=$home/user
mkdir -p "$ANDROID_AVD_HOME" "$ANDROID_USER_HOME"
if [[ ! -f $ANDROID_AVD_HOME/gtasa.ini ]]; then
  echo no | avdmanager create avd -n gtasa -k "system-images;android-30;google_apis;x86_64" -d pixel_4 \
    -p "$ANDROID_AVD_HOME/gtasa.avd" >/dev/null
  # room for the game's OBBs (2.5 GB) and the app
  printf 'disk.dataPartition.size=8G\nhw.ramSize=4096\nhw.gpu.enabled=yes\nhw.gpu.mode=swiftshader_indirect\n' \
    >> "$ANDROID_AVD_HOME/gtasa.avd/config.ini"
fi

view=(-no-window)
((window)) && view=()
emulator -avd gtasa "${view[@]}" -no-audio -no-snapshot -no-boot-anim -gpu swiftshader_indirect -accel on \
  > "$home/emulator.log" 2>&1 &
emu=$!
stop() {
  # everything the device logged, for a run that went wrong
  adb logcat -d > "$home/logcat.txt" 2>/dev/null || true
  ((keep)) && return
  adb emu kill >/dev/null 2>&1 || true
  wait $emu 2>/dev/null || true
}
trap stop EXIT

echo "booting the emulator..."
adb wait-for-device
until [[ $(adb shell getprop sys.boot_completed 2>/dev/null | tr -d '\r') == 1 ]]; do sleep 2; done
echo "ABIs: $(adb shell getprop ro.product.cpu.abilist | tr -d '\r')"
# Android 11's scoped storage keeps adb's shell out of another app's Android/obb/ and Android/data/: as root (the
# google_apis image allows it) the files can be put there
adb root >/dev/null
adb wait-for-device

adb uninstall $package >/dev/null 2>&1 || true
# the app's files from earlier runs: a new install gets a new uid, and files the old one owned (the game's CINFO.BIN,
# its settings) can't be written by it; the game then crashed loading a new game (the original game too)
adb shell rm -rf /data/media/0/Android/data/$package
adb install -r -g --abi "$abi" "$apk"
# through the storage's backing folder, then given the owner and SELinux label files the app may read (pushed as
# root, they'd get a label it can't: the game then says its OBBs aren't there)
media=/data/media/0/Android
adb shell mkdir -p $media/obb/$package
for obb in "$obbs"/*.obb; do
  adb push "$obb" $media/obb/$package/ >/dev/null
done
# Android 11 shows an app its Android/obb and Android/data folders only when the app owns them: its uid, with the
# groups ext_obb_rw (1079) and ext_data_rw (1078)
uid=$(adb shell stat -c %u /data/data/$package | tr -d '\r')
fixfiles() {  # dir group: the app's own, and the labels restorecon gives
  adb shell chown -R "$uid:$2" "$1"
  adb shell restorecon -R "$1" >/dev/null
}
fixfiles $media/obb/$package 1079

# A fresh install first asks to sign in to the Social Club: OFFLINE (where it is on this AVD's screen, pixel_4
# landscape) goes on to the game
offline() {
  adb shell input tap 1878 903
}

# the first start makes the game's user area and logs where the mods folder is ("mods: mods folder: ...")
adb logcat -c
activity=$(adb shell cmd package resolve-activity --brief $package | tr -d '\r' | tail -1)
adb shell am start -n "$activity" >/dev/null
folder=
for i in $(seq 180); do
  folder=$(adb logcat -d -s gtasa-mods | sed -n 's/.*mods: mods folder: //p' | tr -d '\r' | head -1)
  [[ -n $folder ]] && break
  ((i % 20 == 15)) && offline
  sleep 1
done
adb shell am force-stop $package
[[ -n $folder ]] || { echo "tools/android-emu.sh: the game never said where its mods folder is" >&2; exit 1; }
echo "mods folder: $folder"

# the same folder through the backing storage, owned and labelled as the app's own files (it writes its data areas
# there)
backing=${folder/#\/storage\/emulated\/0/\/data\/media\/0}
# only this run's mods (the AVD keeps the last run's, data areas included)
adb shell rm -rf "$backing"
adb shell mkdir -p "$backing"
adb push "$mods"/. "$backing"/ >/dev/null

printf 'GTASA_MODS_TEST=newgame\nGTASA_MODS_TEST_FRAMES=%s\n' "$frames" > "$home/test.cfg"
adb push "$home/test.cfg" "$backing/test.cfg" >/dev/null
fixfiles "$backing" 1078

adb logcat -c
adb shell am start -n "$activity" >/dev/null
status=1
asked=$SECONDS
deadline=$((SECONDS + timeout))
while ((SECONDS < deadline)); do
  # until the game is past the Social Club screen (this start's toolkit has logged: logcat -c can leave the first
  # start's lines, so by this process's id), every 20 seconds
  pid=$(adb shell pidof $package | tr -d '\r' || true)
  if ((SECONDS - asked >= 20)) && ! { [[ -n $pid ]] && adb logcat -d --pid="$pid" -s gtasa-mods | grep -q 'mods folder'; }; then
    offline
    asked=$SECONDS
  fi
  if adb logcat -d -s gtasa-mods | grep -q 'mods: test: .* \(passed\|FAILED\)'; then
    adb logcat -d -s gtasa-mods | grep -q 'mods: test: .* passed' && status=0
    break
  fi
  if ! adb shell pidof $package >/dev/null 2>&1 && ((SECONDS > deadline - timeout + 60)); then
    echo "tools/android-emu.sh: the game isn't running any more" >&2
    break
  fi
  sleep 5
done
adb logcat -d -s gtasa-mods | sed -n 's/.*gtasa-mods: //p' | tr -d '\r'
adb shell rm "$backing/test.cfg" >/dev/null 2>&1 || true
((status == 0)) && echo "android-emu ($abi): passed" || echo "android-emu ($abi): FAILED or timed out"
exit $status
