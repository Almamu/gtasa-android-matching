#!/usr/bin/env bash
set -euo pipefail

version=v012
sha256=b409c55904c909ac3aeda3fb1253319f86a89ddd1ba31a5dec33d4a06414c72a
git_version=2.56.0
git_sha256=aa81cc80b721cf288eecd74032b34433a00fd3702c9731e19f2896d49db818b4
tool_dir="$RUNNER_TEMP/nix-portable-bin"
tool="$tool_dir/nix-portable"
git_dir="$RUNNER_TEMP/static-git-$git_version"
git_archive="$RUNNER_TEMP/static-git-$git_version.tar.gz"
portable_home="$RUNNER_TEMP/nix-portable-home"
portable_store="$RUNNER_TOOL_CACHE/nix-portable-$version"

mkdir -p "$tool_dir" "$git_dir" "$portable_home" "$portable_store"
curl -fsSL --retry 3 \
  "https://github.com/DavHau/nix-portable/releases/download/$version/nix-portable-x86_64" \
  -o "$tool"
echo "$sha256  $tool" | sha256sum --check --status || {
  echo "::error::the downloaded nix-portable binary failed its SHA-256 check"
  exit 1
}
chmod +x "$tool"
curl -fsSL --retry 3 \
  "https://github.com/darkvertex/static-git/releases/download/$git_version/git-binaries.linux-64bit.tar.gz" \
  -o "$git_archive"
echo "$git_sha256  $git_archive" | sha256sum --check --status || {
  echo "::error::the downloaded static Git archive failed its SHA-256 check"
  exit 1
}
tar -xzf "$git_archive" -C "$git_dir" git
chmod +x "$git_dir/git"
rm "$git_archive"
ln -sf "$tool" "$tool_dir/nix-shell"
echo "$tool_dir" >> "$GITHUB_PATH"
echo "$git_dir" >> "$GITHUB_PATH"
echo "NP_LOCATION=$portable_store" >> "$GITHUB_ENV"
echo "NP_GIT=$git_dir/git" >> "$GITHUB_ENV"
echo "HOME=$portable_home" >> "$GITHUB_ENV"
