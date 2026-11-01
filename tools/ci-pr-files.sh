#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

[[ $# == 2 ]] || { echo "usage: $0 PR_CHECKOUT HEAD_SHA" >&2; exit 2; }
python3 tools/ci-pr-files.py "$1" "$2"
