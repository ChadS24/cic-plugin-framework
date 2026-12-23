# Shared by the USB installer and the package worker.
# ini_kv: normalise one "key = value ; comment" line already split at '=' into K and VAL,
# as the runtime parser (plugin_ini.c) reads it: blanks around the key and before the
# value are dropped, and so is a ';' or '#' comment. Trailing blanks and a CR are left to
# the callers' own filters and to cfwtool tmpl. Only parameter expansion: no sed on the CIC.
ini_kv() {
 K=${K#"${K%%[! 	]*}"}
 K=${K%%[ 	]*}
 VAL=${VAL%%[;#]*}
 VAL=${VAL#"${VAL%%[! 	]*}"}
}

inst() {
 if "$V" verify "$2" "$1"; then echo "SAME $2"; return 0; fi
 cp "$1" "$2.new" || { echo "CP_FAIL $2"; rm -f "$2.new"; return 1; }
 "$V" verify "$2.new" "$1" || { echo "VERIFY_FAIL $2"; rm -f "$2.new"; return 1; }
 chmod "$3" "$2.new"
 mv -f "$2.new" "$2" || { echo "MV_FAIL $2"; return 1; }
 "$V" verify "$2" "$1" || { echo "FINAL_FAIL $2"; return 1; }
 echo "INSTALLED $2"; CHANGED=1
}

rw() { mount -uw "$EFS" || mount -u -w /dev/fs0p3 "$EFS"; }
ro() { flush; mount -ur "$EFS" || mount -u -r /dev/fs0p3 "$EFS" || return 1; flush; }

# efs_free: FREE = KiB libres en la flash (vacío si df no se puede leer).
efs_free() {
 FREE=
 df -k "$EFS" > /tmp/cfw_df 2>/dev/null
 while read A B C D E; do
  case "$D" in
   *[!0-9]*|"") ;;
   *) FREE=$D;;
  esac
 done < /tmp/cfw_df
 rm -f /tmp/cfw_df
 echo "EFS_FREE_KB ${FREE:-?}"
}

sync_slots() {
WANT="$DIR/.slots"  # /tmp has no directories on the CIC (mkdir: Function not implemented)
rm -rf "$WANT"; mkdir "$WANT" || { echo NO_TMP_SLOTS; return 1; }
: > "$WANT/routes.ini" || return 1
SEEN=" "
NSLOT=0
add_slot() {
 PID=; PNAME=; PMENU=
 while IFS='=' read K VAL; do
  ini_kv
  case "$K" in
   id) PID=$VAL;;
   name) PNAME=$VAL;;
   menu) PMENU=$VAL;;
  esac
 done < "$1"
 PID=${PID%%[!a-z0-9-]*}
 [ -n "$PID" ] && [ -n "$PNAME" ] || { echo "SLOT_SKIP_BAD_INI $1"; return 0; }
 case "$SEEN" in *" $PID "*) return 0;; esac
 case "$PMENU" in
  VehicleInformation*) PMENU=VehicleInformation;;
  Settings*) PMENU=Settings;;
  Navigation*) PMENU=Navigation;;
  Radio*) PMENU=Radio;;
  Phone*) PMENU=Phone;;
  OnlineServices*) PMENU=OnlineServices;;
  Addressbook*) PMENU=Addressbook;;
  *) PMENU=Multimedia;;
 esac
 R=
 N=0
 for S in $SLOTS; do
  [ "$N" = "$NSLOT" ] && { R=$S; break; }
  N=$((N + 1))
 done
 if [ -z "$R" ]; then echo "SLOT_LIMIT $PID (max $NSLOT entries; open it from Settings > CFW)"; return 0; fi
 NSLOT=$((NSLOT + 1))
 SEEN="$SEEN$PID "
 mkdir "$WANT/$R" &&
 "$V" tmpl "$PAY/slot.xml" "$WANT/$R/$R.xml" "$PMENU" "$PNAME" "$R" &&
 "$V" tmpl "$PAY/slot.manifest" "$WANT/$R/$R.manifest" "$PMENU" "$PNAME" "$R" || {
  echo "SLOT_BUILD_FAIL $PID"; return 1; }
 echo "$R=$PID" >> "$WANT/routes.ini" || return 1
 echo "SLOT $R $PMENU $PID"
}
for A in "$DIR"/apps/*/active; do
 [ -f "$A" ] || continue
 read VER < "$A"
 VER=${VER%%[!A-Za-z0-9._-]*}
 [ -f "${A%/active}/$VER/plugin.ini" ] && { add_slot "${A%/active}/$VER/plugin.ini" || return 1; }
done
# CFW 0.9: a flash entry is only its manifest, which loads CFW.so and reads its XML from
# $DIR/entries on the HDD (deferred start in the bootstrap). Older entries also carried
# Rnn.so and Rnn.xml in flash: they are removed here.
mkdir -p "$DIR/entries" || { echo ENTRIES_DIR_FAIL; return 1; }
for R in $SLOTS; do
 if [ -d "$WANT/$R" ]; then
  inst "$WANT/$R/$R.xml" "$DIR/entries/$R.xml" 644 || { echo "ENTRY_XML_FAIL $R"; return 1; }
 elif [ -f "$DIR/entries/$R.xml" ]; then
  rm -f "$DIR/entries/$R.xml" && echo "ENTRY_XML_REMOVED $R"
 fi
done
SCHG=0
for R in $SLOTS; do
 if [ -d "$WANT/$R" ]; then
  "$V" verify "$PLUG/$R/$R.manifest" "$WANT/$R/$R.manifest" || SCHG=1
  { [ -f "$PLUG/$R/$R.so" ] || [ -f "$PLUG/$R/$R.xml" ]; } && SCHG=1
 elif [ -d "$PLUG/$R" ]; then
  SCHG=1
 fi
done
if [ "$SCHG" = 1 ]; then
 efs_free
 if [ -n "$FREE" ] && [ "$FREE" -lt $((MIN_FREE_KB + 2 * NSLOT)) ]; then
  echo EFS_FULL_NO_SLOTS; return 1
 elif rw; then
  OK=1
  for R in $SLOTS; do
   if [ -d "$WANT/$R" ]; then
    mkdir -p "$PLUG/$R" || OK=0
    # old layout: free the flash first; the manifest switches the entry to CFW.so
    [ "$OK" = 1 ] && rm -f "$PLUG/$R/$R.so" "$PLUG/$R/$R.xml" "$PLUG/$R"/.$R.*.new
    S=manifest
    if [ "$OK" = 1 ] && ! "$V" verify "$PLUG/$R/$R.$S" "$WANT/$R/$R.$S"; then
     cp "$WANT/$R/$R.$S" "$PLUG/$R/.$R.$S.new" && chmod 555 "$PLUG/$R/.$R.$S.new" &&
     mv -f "$PLUG/$R/.$R.$S.new" "$PLUG/$R/$R.$S" && "$V" verify "$PLUG/$R/$R.$S" "$WANT/$R/$R.$S" || OK=0
    fi
   elif [ -d "$PLUG/$R" ]; then
    rm -f "$PLUG/$R"/* && "$V" rmdir "$PLUG/$R" && echo "SLOT_REMOVED $R" || OK=0
   fi
  done
  ro || return 1
  if [ "$OK" = 1 ]; then echo SLOTS_INSTALLED; else echo "SLOTS_WRITE_FAILED"; ls -l "$PLUG"; return 1; fi
  CHANGED=1
 else
  echo "REMOUNT_RW_FAIL_NO_SLOTS"; return 1
 fi
else
 echo SLOTS_SAME
fi
inst "$WANT/routes.ini" "$DIR/routes.ini" 644 || { echo ROUTES_WRITE_FAILED; return 1; }

for ALT in "$HBUSER"/*/ro/Plugins; do
 [ -d "$ALT" ] || continue
 for R in $SLOTS; do
  if [ -d "$WANT/$R" ]; then
   mkdir -p "$ALT/$R" && inst "$WANT/$R/$R.manifest" "$ALT/$R/$R.manifest" 644 || return 1
   [ -f "$ALT/$R/$R.xml" ] && { rm -f "$ALT/$R/$R.xml"; CHANGED=1; }
  elif [ -d "$ALT/$R" ]; then
   rm -f "$ALT/$R"/* && "$V" rmdir "$ALT/$R" && echo "ALT_REMOVED $ALT/$R" || return 1; CHANGED=1
  fi
 done
done
return 0
}
