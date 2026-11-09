# The mod SDK's environment: clang 21 with its wasm32 target, wasm-ld (lld) and python3 (the manifest and packaging
# scripts), on the nixpkgs nix/ci-shell.nix pins. nix-shell toolkit/sdk/shell.nix --run toolkit/sdk/build-mods.sh
{ pkgs ? import (builtins.fetchTarball {
    url = "https://github.com/cachix/devenv-nixpkgs/archive/760b85220489f69855e6df78a6d1dad5873f8bf6.tar.gz";
    sha256 = "sha256-4AdYH2HoD21mys5lk9NoDcM2Z7iPeEUjxJeGE3Pw278=";
  }) { } }:

pkgs.mkShellNoCC {
  # unwrapped: Nix's cc-wrapper adds host flags (hardening, glibc paths) that don't apply to wasm32
  nativeBuildInputs = [ pkgs.llvmPackages_21.clang-unwrapped pkgs.llvmPackages_21.lld pkgs.python3 ];
}
