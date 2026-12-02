#!/bin/sh
# Manual standalone demo. No flash writes, installation, or HmiMain hooks.
dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd) || exit 1
lock=/tmp/cicfw-gfx.lock
log=/tmp/cicfw-gfx.log
if ! mkdir "$lock" 2>/dev/null; then
    echo "Demo already running or stale lock: $lock (see README)" >&2
    exit 1
fi
pid=
pending=0
cleanup() {
    result=$?
    trap - 0
    trap '' 1 2 15
    if [ -n "$pid" ]; then
        kill -TERM "$pid" 2>/dev/null
        wait "$pid" 2>/dev/null
    fi
    # Only a successfully registered renderer leaves this per-run marker.
    # Normal close removes it; collision/argument/GF failures never create it.
    if [ -f "$lock/owner" ]; then
        "$dir/cicfw-gfx" --restore "$lock/owner" >>"$log" 2>&1 || result=1
    fi
    rmdir "$lock" 2>/dev/null
    exit "$result"
}
trap cleanup 0
trap 'pending=129; if [ -n "$pid" ]; then exit 129; fi' 1
trap 'pending=130; if [ -n "$pid" ]; then exit 130; fi' 2
trap 'pending=143; if [ -n "$pid" ]; then exit 143; fi' 15
chmod +x "$dir/cicfw-gfx" || exit 1
if [ "$pending" -ne 0 ]; then exit "$pending"; fi
"$dir/cicfw-gfx" --seconds "${1:-15}" --owner "$lock/owner" >"$log" 2>&1 &
pid=$!
if [ "$pending" -ne 0 ]; then exit "$pending"; fi
wait "$pid"
result=$?
pid=
exit "$result"
