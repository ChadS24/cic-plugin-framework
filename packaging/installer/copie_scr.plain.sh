#!/bin/ksh
# Instalador USB de CIC Plugin Framework (CFW) para BMW CIC HIGH. Basado en el de
# AAPlugin (cic-aa-plugin/installer). El CIC ejecuta /fs/usb0/copie_scr.sh
# (codificado) al insertar el USB con el CIC ya arrancado; un USB ya puesto al
# arrancar no se ejecuta.
#
#  1. Exporta los logs compartidos del framework y sus plugins (CFWLOGS/).
#     Con CFW/logs_only, termina después de exportar.
#  2. Instala lo que difiera de la carga del USB (CFW/):
#       HDD   /mnt/hbdebug/cicfw : runtime.so pkg.sh
#       flash /mnt/EFS_RO/Hmi/data/ro/Plugins/CFW : CFW.so CFW.xml CFW.manifest
#       alt   /mnt/hbuser/*/ro/Plugins/CFW (si existe) : CFW.xml CFW.manifest
#       entradas por plugin: Plugins/R00..R03 en la sección BMW de su plugin.ini
#       (menu=), para las apps instaladas en el HDD y las de USB plugins/;
#       routes.ini en el HDD asocia cada entrada a su ID.
#     Antes de cambiar la flash guarda la versión anterior en el USB (CFWBACKUP/).
#  3. Con CFW/uninstall en el USB: desinstala (flash, alt y runtime; las apps de
#     /mnt/hbdebug/cicfw/apps se conservan salvo que exista CFW/uninstall_apps).
#  4. Reinicia el CIC solo si algo cambió (nunca entra en bucle).
# Informe solo en el USB: CFWINSTALL.TXT. No toca AAP ni ningún otro plugin.
# Progreso en pantalla con CFW/cfwsplash (cicfw-gfx --progress, LVGL sobre el
# layermanager, como aapsplash): lee /tmp/cfw_progress y se cierra solo.
# Los plugins (USB /plugins/<id>) se instalan después desde Ajustes > Ajustes CFW.
PATH=/bin:/usr/bin:/sbin:/usr/sbin:/opt/bin:/mnt/EFS_RO/opt/bin:/mnt/EFS_RO/bin:/proc/boot
export PATH
umask 022
USB=/fs/usb0
PAY="$USB/CFW"
LOG="$USB/CFWINSTALL.TXT"
DIR=/mnt/hbdebug/cicfw
EFS=/mnt/EFS_RO
PLUG=$EFS/Hmi/data/ro/Plugins
TARGET="$PLUG/CFW"
HBUSER=/mnt/hbuser
V=/tmp/cfwtool
PROG=/tmp/cfw_progress
SPL=/tmp/cfwsplash
SPLOWN=/tmp/cfwsplash.owner
SPLPID=
MIN_FREE_KB=64
SLOTS="R00 R01 R02 R03"
[ -d "$PAY" ] || exit 0
echo "CFW installer @VERSION@" > "$LOG" || exit 80
exec >> "$LOG" 2>&1
flush() { /bin/sync 2>/dev/null; sync 2>/dev/null; }
prog() { echo "$*" > "$PROG"; }
copy_log() {
 if cp "$1" "$2.new" && mv -f "$2.new" "$2"; then
  echo "LOG_COPIED $3"
  return 0
 fi
 rm -f "$2.new"
 echo "LOG_COPY_FAIL $3"
 return 1
}
# usbdir: crea un directorio bajo $USB nivel a nivel. "mkdir -p" del CIC intenta
# crear /fs y falla con "Function not implemented" (car 2026-12-13: backup abortado).
usbdir() {
 [ -d "$1" ] && return 0
 usbdir "${1%/*}" || return 1
 mkdir "$1" 2>/dev/null || [ -d "$1" ]
}
# disk_report: espacio libre y uso por carpeta de /mnt/hbdebug (solo informe).
disk_report() {
 DR="$1"
 {
  echo "== df -k /mnt/hbdebug =="; df -k /mnt/hbdebug 2>&1
  echo "== du -sk /mnt/hbdebug/* =="; du -sk /mnt/hbdebug/* 2>&1
  echo "== du -sk $DIR/* $DIR/.slots/* $DIR/apps/* $DIR/logs/* =="
  du -sk "$DIR"/* "$DIR"/.slots/* "$DIR"/apps/* "$DIR"/logs/* 2>&1
  echo "== ls -lR $DIR/apps (3 niveles) =="; ls -l "$DIR"/apps "$DIR"/apps/* 2>&1
 } > "$DR" 2>&1
}
export_logs() {
 [ -d "$DIR" ] || return 0
 DEST="$USB/CFWLOGS"
 usbdir "$DEST" || return 1
 disk_report "$DEST/disk.txt" && echo "LOG_COPIED disk.txt"
 LOG_RESULT=0
 for B in pkg.status pkg.err autostart.fail; do
  [ -f "$DIR/$B" ] || continue
  copy_log "$DIR/$B" "$DEST/$B" "$B" || LOG_RESULT=1
 done
 if [ -f "$DIR/logs/framework.log" ]; then
  copy_log "$DIR/logs/framework.log" "$DEST/framework.log" framework.log || LOG_RESULT=1
 elif [ -f "$DIR/runtime.log" ]; then
  copy_log "$DIR/runtime.log" "$DEST/runtime.log" runtime.log || LOG_RESULT=1
 fi
 for F in "$DIR"/logs/*/plugin.log; do
  [ -f "$F" ] || continue
  PLUGIN_DIR=${F%/plugin.log}
  PLUGIN_ID=${PLUGIN_DIR##*/}
  if usbdir "$DEST/$PLUGIN_ID"; then
   copy_log "$F" "$DEST/$PLUGIN_ID/plugin.log" "$PLUGIN_ID/plugin.log" || LOG_RESULT=1
  else
   echo "LOG_COPY_FAIL $PLUGIN_ID/plugin.log"
   LOG_RESULT=1
  fi
 done
 return "$LOG_RESULT"
}
if [ -f "$PAY/logs_only" ]; then
 export_logs
 RESULT=$?
 flush
 exit "$RESULT"
fi
# Espera a que el splash se cierre (sale solo 4 s después de 100 o ERR) y, si no
# devolvió la pantalla al HMI, la restaura con su archivo de dueño.
splash_end() {
 [ -n "$SPLPID" ] || return 0
 N=0
 while kill -0 "$SPLPID" 2>/dev/null && [ "$N" -lt 10 ]; do sleep 1; N=$((N + 1)); done
 kill "$SPLPID" 2>/dev/null
 [ -f "$SPLOWN" ] && "$SPL" --restore "$SPLOWN" && echo "SPLASH_RESTORED"
 rm -f "$PROG"
 SPLPID=
}
# Cualquier salida con error se muestra en pantalla.
trap 'RC=$?; if [ "$RC" != 0 ]; then prog "ERR ERROR $RC - VER / SEE CFWINSTALL.TXT"; fi; splash_end; flush' EXIT
date 2>/dev/null
prog "2 INICIANDO / STARTING"
rm -f "$SPLOWN"
if [ -f "$PAY/cfwsplash" ]; then
 cp "$PAY/cfwsplash" "$SPL" && chmod 755 "$SPL" && {
  LD_LIBRARY_PATH=/usr/lib:/lib:/lib/dll:/proc/boot:$LD_LIBRARY_PATH "$SPL" --progress "$PROG" --owner "$SPLOWN" </dev/null >/dev/null 2>&1 &
  SPLPID=$!; echo "SPLASH_STARTED"; }
fi

# ---- ayudante (comparar bytes, reinicio limpio) desde el USB ----
cp "$PAY/cfwtool" "$V" && chmod 755 "$V" || { echo NO_HELPER; flush; exit 81; }
"$V" verify "$V" "$PAY/cfwtool" || { echo HELPER_BAD; flush; exit 81; }
CHANGED=0

# inst SRC DST MODE: copia solo si difiere, verifica y renombra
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
ro() { flush; mount -ur "$EFS" || mount -u -r /dev/fs0p3 "$EFS"; flush; }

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

# backup: copia la carpeta CFW actual de la flash al USB (CFWBACKUP/<n>/) una vez
# por estado: si la última copia es idéntica no repite.
backup() {
 [ -f "$TARGET/CFW.so" ] || { echo "BACKUP_NONE (no habia CFW en flash)"; return 0; }
 N=1
 while [ -d "$USB/CFWBACKUP/$N" ]; do N=$((N + 1)); done
 L=$((N - 1))
 if [ "$L" -gt 0 ]; then
  SAMEB=1
  for S in so xml manifest; do "$V" verify "$USB/CFWBACKUP/$L/CFW.$S" "$TARGET/CFW.$S" || SAMEB=0; done
  [ "$SAMEB" = 1 ] && { echo "BACKUP_EXISTS CFWBACKUP/$L"; return 0; }
 fi
 usbdir "$USB/CFWBACKUP/$N" || return 1
 cp "$TARGET"/CFW.* "$USB/CFWBACKUP/$N/" || return 1
 for S in so xml manifest; do
  [ -f "$TARGET/CFW.$S" ] || continue
  "$V" verify "$USB/CFWBACKUP/$N/CFW.$S" "$TARGET/CFW.$S" || return 1
 done
 echo "BACKUP_SAVED CFWBACKUP/$N"; flush
}

# ---- 1. logs CIC -> USB ----
prog "5 GUARDANDO LOGS / SAVING LOGS"
export_logs || echo "LOG_EXPORT_INCOMPLETE"

# Limpieza opcional (CFW/clean_space): restos de scripts USB anteriores en /mnt/hbdebug
# (CicCmd*, CicRecover*, CicMenuDemo*; en el coche ocupaban 135 de 168 MB). No toca cicfw,
# aap, cicaa, cicdsp*, cictls ni core. El estado antes ya esta en CFWLOGS/disk.txt.
if [ -f "$PAY/clean_space" ]; then
 echo "CLEAN_SPACE"
 for D in /mnt/hbdebug/CicCmd* /mnt/hbdebug/CicRecover* /mnt/hbdebug/CicMenuDemo*; do
  [ -d "$D" ] || continue
  rm -rf "$D" && echo "CLEANED $D" || echo "CLEAN_FAIL $D"
 done
 flush
 df -k /mnt/hbdebug 2>&1
fi

# ---- 3. desinstalar ----
if [ -f "$PAY/uninstall" ]; then
 echo "UNINSTALL"
 prog "30 DESINSTALANDO / UNINSTALLING"
 if [ -d "$TARGET" ]; then
  backup || { echo BACKUP_FAILED_NO_CHANGE; flush; exit 84; }
  rw || { echo REMOUNT_RW_FAIL_NO_CHANGE; flush; exit 85; }
  rm -f "$TARGET"/CFW.* "$TARGET"/.CFW.*.new && rmdir "$TARGET" && echo "FLASH_REMOVED" || echo "FLASH_REMOVE_FAILED"
  ro
  CHANGED=1
 fi
 for R in $SLOTS; do
  [ -d "$PLUG/$R" ] || continue
  rw || { echo REMOUNT_RW_FAIL; break; }
  rm -f "$PLUG/$R"/* && rmdir "$PLUG/$R" && echo "SLOT_REMOVED $R" || echo "SLOT_REMOVE_FAILED $R"
  ro
  CHANGED=1
 done
 for ALT in "$HBUSER"/*/ro/Plugins; do
  for R in CFW $SLOTS; do
   [ -d "$ALT/$R" ] || continue
   rm -f "$ALT/$R"/* && rmdir "$ALT/$R" && echo "ALT_REMOVED $ALT/$R"
   CHANGED=1
  done
 done
 if [ -d "$DIR" ]; then
  rm -f "$DIR/runtime.so" "$DIR/libcicfw-gfx.so" "$DIR/libcicfw-lvgl8.so.1" "$DIR/libcicfw-ui.so.1" "$DIR/LVGL-LICENCE.txt" "$DIR/pkg.sh" "$DIR/pkg.lock" "$DIR/pkg.status" "$DIR/autostart.fail" "$DIR/routes.ini" && echo "RUNTIME_REMOVED"
  if [ -f "$PAY/uninstall_apps" ]; then
   rm -rf "$DIR" && echo "APPS_REMOVED"
  else
   echo "APPS_KEPT $DIR/apps (CFW/uninstall_apps para borrarlas)"
  fi
  CHANGED=1
 fi
 flush
 if [ "$CHANGED" = 1 ]; then
  echo "UNINSTALLED_REBOOTING"; prog "100 DESINSTALADO - REINICIANDO CIC / REMOVED - RESTARTING CIC"; splash_end; flush; "$V" sysreboot
 else
  echo "NOTHING_TO_UNINSTALL"; prog "100 NADA QUE DESINSTALAR / NOTHING TO REMOVE"
 fi
 exit 0
fi

# ---- 2a. HDD ----
prog "20 INSTALANDO RUNTIME / INSTALLING RUNTIME"
mkdir -p "$DIR" "$DIR/data" "$DIR/logs" || { echo NO_HDD_DIR; flush; exit 82; }
# pkg.lock de un pkg.sh cortado (reinicio/apagado a mitad): el menu queda "ocupado"
# para siempre y no ofrece instalar (car 2026-12-13: lock del 10-12). El instalador
# USB corre al insertar, fuera de Gestionar apps: se considera huerfano.
if [ -f "$DIR/pkg.lock" ]; then
 ls -l "$DIR/pkg.lock"
 rm -f "$DIR/pkg.lock" && echo "STALE_PKG_LOCK_REMOVED" || echo "STALE_PKG_LOCK_REMOVE_FAILED"
fi
inst "$PAY/runtime.so" "$DIR/runtime.so" 644 || { flush; exit 82; }
inst "$PAY/libcicfw-gfx.so" "$DIR/libcicfw-gfx.so" 644 || { flush; exit 82; }
inst "$PAY/LVGL-LICENCE.txt" "$DIR/LVGL-LICENCE.txt" 644 || { flush; exit 82; }
inst "$PAY/pkg.sh" "$DIR/pkg.sh" 755 || { flush; exit 82; }

# ---- 2b. flash ----
prog "50 INSTALANDO PLUGIN CFW / INSTALLING CFW PLUGIN"
PCHG=0
for S in so xml manifest; do "$V" verify "$TARGET/CFW.$S" "$PAY/CFW.$S" || PCHG=1; done
if [ "$PCHG" = 1 ]; then
 # Espacio: la flash del CIC suele ir al 99 %. Sin df legible se sigue con aviso.
 # Sin case dentro de $( ): el pdksh del CIC no lo parsea (syntax error `;;').
 efs_free
 if [ -n "$FREE" ] && [ "$FREE" -lt "$MIN_FREE_KB" ]; then
  echo "EFS_FULL_NO_CHANGE (necesita $MIN_FREE_KB KiB)"; flush; exit 87
 fi
 backup || { echo BACKUP_FAILED_NO_CHANGE; flush; exit 84; }
 flush
 rw || { echo REMOUNT_RW_FAIL_NO_CHANGE; flush; exit 85; }
 OK=1
 mkdir -p "$TARGET" || OK=0
 for S in so xml manifest; do
  [ "$OK" = 1 ] || break
  cp "$PAY/CFW.$S" "$TARGET/.CFW.$S.new" && "$V" verify "$TARGET/.CFW.$S.new" "$PAY/CFW.$S" || OK=0
 done
 if [ "$OK" = 1 ]; then
  for S in so xml manifest; do
   chmod 555 "$TARGET/.CFW.$S.new"
   mv -f "$TARGET/.CFW.$S.new" "$TARGET/CFW.$S" && "$V" verify "$TARGET/CFW.$S" "$PAY/CFW.$S" || OK=0
  done
 fi
 rm -f "$TARGET"/.CFW.*.new
 ro
 if [ "$OK" != 1 ]; then echo "PLUGIN_WRITE_FAILED (ver CFWBACKUP)"; ls -l "$TARGET"; flush; exit 86; fi
 echo PLUGIN_INSTALLED; CHANGED=1
else
 echo PLUGIN_SAME
fi

# ---- 2d. entradas por plugin (R00..R03) ----
# Una entrada BMW por app, en la sección de su plugin.ini (menu=; Apps o vacío =
# Multimedia). Fuentes: apps del HDD y USB plugins/. Sin sed en el CIC: cfwtool tmpl.
prog "70 ENTRADAS DE APPS / APP ENTRIES"
WANT="$DIR/.slots"  # /tmp has no directories on the CIC (mkdir: Function not implemented)
rm -rf "$WANT"; mkdir "$WANT" || { echo NO_TMP_SLOTS; flush; exit 88; }
: > "$WANT/routes.ini"
SEEN=" "
NSLOT=0
add_slot() {
 PID=; PNAME=; PMENU=
 while IFS='=' read K VAL; do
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
 if [ "$NSLOT" -ge 4 ]; then echo "SLOT_LIMIT $PID (max 4 entradas; abrir desde Ajustes CFW)"; return 0; fi
 R=R0$NSLOT
 NSLOT=$((NSLOT + 1))
 SEEN="$SEEN$PID "
 mkdir "$WANT/$R" &&
 cp "$PAY/$R.so" "$WANT/$R/$R.so" &&
 "$V" tmpl "$PAY/slot.xml" "$WANT/$R/$R.xml" "$PMENU" "$PNAME" "$R" &&
 "$V" tmpl "$PAY/slot.manifest" "$WANT/$R/$R.manifest" "$PMENU" "$PNAME" "$R" || {
  echo "SLOT_BUILD_FAIL $PID"; flush; exit 88; }
 echo "$R=$PID" >> "$WANT/routes.ini"
 echo "SLOT $R $PMENU $PID"
}
for A in "$DIR"/apps/*/active; do
 [ -f "$A" ] || continue
 read VER < "$A"
 VER=${VER%%[!A-Za-z0-9._-]*}
 [ -f "${A%/active}/$VER/plugin.ini" ] && add_slot "${A%/active}/$VER/plugin.ini"
done
for I in "$USB"/plugins/*/plugin.ini; do
 [ -f "$I" ] && add_slot "$I"
done
SCHG=0
for R in $SLOTS; do
 if [ -d "$WANT/$R" ]; then
  for S in so xml manifest; do "$V" verify "$PLUG/$R/$R.$S" "$WANT/$R/$R.$S" || SCHG=1; done
 elif [ -d "$PLUG/$R" ]; then
  SCHG=1
 fi
done
if [ "$SCHG" = 1 ]; then
 efs_free
 if [ -n "$FREE" ] && [ "$FREE" -lt $((MIN_FREE_KB + 12 * NSLOT)) ]; then
  echo "EFS_FULL_NO_SLOTS (apps solo desde Ajustes CFW)"
 elif rw; then
  OK=1
  for R in $SLOTS; do
   if [ -d "$WANT/$R" ]; then
    mkdir -p "$PLUG/$R" || OK=0
    for S in so xml manifest; do
     [ "$OK" = 1 ] || break
     cp "$WANT/$R/$R.$S" "$PLUG/$R/.$R.$S.new" && chmod 555 "$PLUG/$R/.$R.$S.new" &&
     mv -f "$PLUG/$R/.$R.$S.new" "$PLUG/$R/$R.$S" && "$V" verify "$PLUG/$R/$R.$S" "$WANT/$R/$R.$S" || OK=0
    done
   elif [ -d "$PLUG/$R" ]; then
    rm -f "$PLUG/$R"/* && rmdir "$PLUG/$R" && echo "SLOT_REMOVED $R" || OK=0
   fi
  done
  ro
  if [ "$OK" = 1 ]; then echo SLOTS_INSTALLED; else echo "SLOTS_WRITE_FAILED"; ls -l "$PLUG"; fi
  CHANGED=1
 else
  echo "REMOUNT_RW_FAIL_NO_SLOTS"
 fi
else
 echo SLOTS_SAME
fi
inst "$WANT/routes.ini" "$DIR/routes.ini" 644 || echo ROUTES_WRITE_FAILED

prog "85 COMPROBANDO / CHECKING"
# ---- 2c. HmiMain alternativo en /mnt/hbuser (lee manifiestos de su propio ro) ----
for ALT in "$HBUSER"/*/ro/Plugins; do
 [ -d "$ALT" ] || continue
 mkdir -p "$ALT/CFW" || { echo "ALT_DIR_FAIL $ALT"; continue; }
 for S in xml manifest; do inst "$PAY/CFW.$S" "$ALT/CFW/CFW.$S" 644; done
 for R in $SLOTS; do
  if [ -d "$WANT/$R" ]; then
   mkdir -p "$ALT/$R" && for S in xml manifest; do inst "$WANT/$R/$R.$S" "$ALT/$R/$R.$S" 644; done
  elif [ -d "$ALT/$R" ]; then
   rm -f "$ALT/$R"/* && rmdir "$ALT/$R" && echo "ALT_REMOVED $ALT/$R"; CHANGED=1
  fi
 done
 ls -l "$ALT/CFW"
done
ls -l "$TARGET" "$DIR"
flush
if [ "$CHANGED" = 1 ]; then
 echo "INSTALLED_REBOOTING"
 prog "100 HECHO - REINICIANDO CIC / DONE - RESTARTING CIC"
 splash_end
 flush
 "$V" sysreboot
else
 echo "UP_TO_DATE_NO_REBOOT"
 prog "100 YA ESTABA ACTUALIZADO / ALREADY UP TO DATE"
fi
flush
exit 0
