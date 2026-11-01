#!/usr/bin/env bash
set -euo pipefail

version=v012
sha256=b409c55904c909ac3aeda3fb1253319f86a89ddd1ba31a5dec33d4a06414c72a
tool_dir="$RUNNER_TEMP/nix-portable-bin"
tool="$tool_dir/nix-portable"

mkdir -p "$tool_dir"
curl -fsSL --retry 3 \
  "https://github.com/DavHau/nix-portable/releases/download/$version/nix-portable-x86_64" \
  -o "$tool"
echo "$sha256  $tool" | sha256sum --check --status || {
  echo "::error::the downloaded nix-portable binary failed its SHA-256 check"
  exit 1
}
chmod +x "$tool"
ln -sf "$tool" "$tool_dir/nix-shell"
echo "$tool_dir" >> "$GITHUB_PATH"
echo "NP_LOCATION=$RUNNER_TOOL_CACHE/nix-portable-$version" >> "$GITHUB_ENV"
