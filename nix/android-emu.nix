# The Android emulator for the Android game builds' local test runs (research R15, tools/android-emu.sh), and the
# build tools tools/mkgame-apk.sh uses (zipalign, apksigner, keytool). On the nixpkgs nix/ci-shell.nix pins. Android's
# SDK licence is Google's: this shell accepts it (android_sdk.accept_license), as using the emulator requires.
#
#   nix-shell nix/android-emu.nix --run 'tools/android-emu.sh ...'
#
# An x86-64 system image of API 30: it runs ARM apps through its translation layer, both armeabi-v7a and arm64-v8a
# (research R15, checked by task T072). It needs KVM (/dev/kvm).
{ pkgs ? import (builtins.fetchTarball {
    url = "https://github.com/cachix/devenv-nixpkgs/archive/760b85220489f69855e6df78a6d1dad5873f8bf6.tar.gz";
    sha256 = "sha256-4AdYH2HoD21mys5lk9NoDcM2Z7iPeEUjxJeGE3Pw278=";
  }) { config = { android_sdk.accept_license = true; allowUnfree = true; }; } }:

let
  android = pkgs.androidenv.composeAndroidPackages {
    platformVersions = [ "30" ];
    buildToolsVersions = [ "34.0.0" ];
    includeEmulator = true;
    includeSystemImages = true;
    systemImageTypes = [ "google_apis" ];
    abiVersions = [ "x86_64" ];
    includeNDK = false;
  };
  sdk = "${android.androidsdk}/libexec/android-sdk";
in
pkgs.mkShellNoCC {
  packages = [ android.androidsdk pkgs.jdk17_headless pkgs.python3 ];
  ANDROID_SDK_ROOT = sdk;
  ANDROID_HOME = sdk;
  shellHook = ''
    export PATH="${sdk}/build-tools/34.0.0:${sdk}/emulator:${sdk}/platform-tools:$PATH"
  '';
}
