#!/bin/sh
# Run only once the renderer has stopped; restores HMI cid 256 and removes cid 301.
dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd) || exit 1
chmod +x "$dir/cicfw-gfx" || exit 1
"$dir/cicfw-gfx" --restore /tmp/cicfw-gfx.lock/owner
