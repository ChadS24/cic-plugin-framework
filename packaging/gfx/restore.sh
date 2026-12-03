#!/bin/sh
# Run only once the renderer has stopped; restores HMI cid 256 and removes cid 301.
case "$0" in */*) dir=${0%/*} ;; *) dir=. ;; esac
dir=$(CDPATH= cd -- "$dir" && pwd) || exit 1
if [ ! -x "$dir/cicfw-gfx" ]; then chmod +x "$dir/cicfw-gfx" || exit 1; fi
"$dir/cicfw-gfx" --restore /tmp/cicfw-gfx.owner || exit 1
rm /tmp/cicfw-gfx.lock
