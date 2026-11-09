#!/usr/bin/env bash
# The echo test across two programs (US6, T079): us6_echo_server in one mods_host, us6_echo_client in another, on
# 127.0.0.1 and a free port each side reads from its data area's net.txt. Both must pass.
#
#   toolkit/host/net-test.sh build/toolkit-host/mods_host build/mods/sets/net_echo
set -euo pipefail
host=${1:?usage: net-test.sh MODS_HOST NET_ECHO_DIR}
set_dir=${2:?usage: net-test.sh MODS_HOST NET_ECHO_DIR}
work=$(mktemp -d "${TMPDIR:-/tmp}/net-test.XXXXXX")
trap 'kill $server 2>/dev/null || true; rm -rf "$work"' EXIT

# a port nothing listens on (TCP and UDP both bound by the server: it says "listening 0" if one was taken)
port=$((40000 + RANDOM % 20000))
for side in server client; do
  mkdir -p "$work/$side/mods" "$work/$side/user/mods/us6_echo_$side"
  cp "$set_dir/us6_echo_$side".* "$set_dir/permissions.cfg" "$work/$side/mods/"
  echo "127.0.0.1 $port" > "$work/$side/user/mods/us6_echo_$side/net.txt"
done

# paced, so the two programs' frames overlap: the server has frames to spare
GTASA_MODS_HOST_FPS=60 GTASA_MODS_HOST_USER="$work/server/user/" "$host" run "$work/server/mods" 1800 \
  > "$work/server.log" 2>&1 &
server=$!
sleep 0.5
status=0
GTASA_MODS_HOST_FPS=60 GTASA_MODS_HOST_USER="$work/client/user/" "$host" run "$work/client/mods" 900 \
  > "$work/client.log" 2>&1 || status=1
wait $server || status=1
grep -h -E 'us6_echo|verdict' "$work/server.log" "$work/client.log"
((status == 0)) && echo "net-test: passed (port $port)" || echo "net-test: FAILED (port $port)"
exit $status
