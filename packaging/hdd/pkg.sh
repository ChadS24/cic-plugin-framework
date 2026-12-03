#!/bin/sh
# CFW plugin installer (docs/plugins.md). Launched by runtime.so as a separate
# process; never runs on the HMI thread. One operation at a time (pkg.lock).
#   sh pkg.sh install <src-dir> <id> <version>
#   sh pkg.sh remove <id>
# id and version are validated by the runtime ([a-z0-9-] / [A-Za-z0-9._-]).
PATH=/bin:/usr/bin:/mnt/EFS_RO/bin:/mnt/EFS_RO/opt/bin:/opt/bin:$PATH
case "$0" in */*) root=${0%/*} ;; *) root=. ;; esac
lock=$root/pkg.lock
status=$root/pkg.status
apps=$root/apps

if ! (set -C; : > "$lock") 2>/dev/null; then
    echo "error busy" > "$status"
    exit 1
fi
trap 'rm -f "$lock"' 0

fail() {
    echo "error $op $id $1" > "$status"
    exit 1
}

op=$1
case "$op" in
install)
    src=$2 id=$3 ver=$4
    [ -n "$src" ] && [ -n "$id" ] && [ -n "$ver" ] || fail args
    [ -f "$src/plugin.ini" ] || fail no-plugin.ini
    dir=$apps/$id
    [ -d "$apps" ] || mkdir "$apps" || fail mkdir
    [ -d "$dir" ] || mkdir "$dir" || fail mkdir
    rm -rf "$dir/$ver.tmp"
    cp -R "$src" "$dir/$ver.tmp" || { rm -rf "$dir/$ver.tmp"; fail copy; }
    for f in "$dir/$ver.tmp"/*; do
        [ -f "$f" ] && chmod +x "$f"
    done
    rm -rf "$dir/$ver"
    mv "$dir/$ver.tmp" "$dir/$ver" || fail rename
    echo "$ver" > "$dir/active.tmp" || fail active
    mv -f "$dir/active.tmp" "$dir/active" || fail active
    # Old versions go only once the new one is active.
    for d in "$dir"/*; do
        n=${d##*/}
        [ "$n" = active ] || [ "$n" = "$ver" ] || rm -rf "$d"
    done
    echo "ok install $id $ver" > "$status"
    ;;
remove)
    id=$2
    [ -n "$id" ] || fail args
    [ -d "$apps/$id" ] || fail not-installed
    rm -rf "$apps/$id" || fail remove
    echo "ok remove $id" > "$status"
    ;;
*)
    id=-
    fail unknown-op
    ;;
esac
