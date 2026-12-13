# Instalación y recuperación propuestas

Para el paquete 0.8.5 seguir la [guía operativa](hmi-validation.md). Las tareas iniciales que siguen documentan fases anteriores.

## Coding para la integración HMI

Comprobar `REMOTE_HMI=aktiv` antes de diagnosticar la ausencia de `Apps`.
El usuario identifica este requisito. El lector nativo permite verificarlo con
`codingtool get gHMI fREMOTE_HMI`; la configuración inicial del emulador devolvía
`vNICHT_AKTIV`. No confundir la demo LVGL autónoma con la carga del plugin nativo:
la primera funciona independientemente de esta integración.

El `codingtool` del firmware analizado anuncia `set`, pero devuelve
`Writing of Coding Values not allowed` y código 3 al intentar escribir. El
framework no incorpora un escritor de coding. La activación en vehículo se
realiza mediante el procedimiento de codificación correspondiente al CIC.

La prueba del 2026-12-03 se limita a la EEPROM virtual de IDEmu: copia completa
del coding (3072 B) y del bloque HMI (120 B), cambio de un único campo y lectura
posterior `vAKTIV`. Se aplicó antes de arrancar HmiMain mediante una imagen de
arranque temporal; después se restauró la imagen original del emulador. Esto no
demuestra escritura válida, firma, persistencia ni recuperación de coding en coche.

## Flash, una vez

```text
/mnt/EFS_RO/Hmi/data/ro/Plugins/CFW/
  CFW.manifest
  CFW.xml
  CFW.so
```

El manifiesto (`packaging/flash/CFW.manifest`) usa rutas absolutas
`/usr/Hmi/data/ro/Plugins/CFW/` (HmiMain resuelve contra getRo(), no /mnt/EFS_RO)
y la dependencia `pluginAppConnector` MOST/0 copiada de AAP; su necesidad para una
app no-AA está sin verificar. La flash ocupa hoy 8753 B (recibo de build, no df real).
No importar Etch ni rutas ID5 del NBT. La variante con override ro requiere
comprobar la ubicación real del descriptor y manifiesto antes de instalar.

## Tarea 1 (prueba de coche, provisional)

El bootstrap carga la ruta fija `/mnt/hbdebug/cicfw/runtime.so` al recibir el foco
del estado Apps (sin botones; Abrir 101 sigue registrado pero sin botón) y, en
segundo plano, 10 s después de crear el plugin (reintentos cada 5 s mientras falte
el HDD; ver [plugins](plugins.md), "Autoarranque"). El
selector `active`/`releases` de abajo sustituirá esa ruta en Tarea 3.
Historial en IDEmu: el runtime se cargó sin reiniciar HmiMain tras aportar las rutas,
`attach` una vez y `open` repetido; el runtime rellena la lista `raListModel` 103 y
recibe la fila elegida (Parcel `u16 acción + u32 fila`). Rutas respaldadas en RAM o
en `/mnt/HBpersistence` (esto último rompe la NOR emulada con archivos grandes): no
valida un HDD ni su persistencia. Recetas en `out/prepare_*_test_boot.py` (enganche
temporal de coding; restaurar `ifs.bin` después).

Contenido a instalar: `out/pkg/flash/CFW/*` en flash; `out/pkg/hdd/cicfw/runtime.so`
y `pkg.sh` en `/mnt/hbdebug/cicfw/`; plugins en el USB bajo `/plugins/<id>/`
(formato y operaciones en [plugins](plugins.md)). El USB de prueba llevará dos XML:
completo (14 data request models) y seguro (sin los 4 tipos solo vistos en el
binario: acceleration, mileage_in_km, tankrange, vin), por si HmiMain rechaza el
completo y `Apps` no aparece en el menú (XML seguro: pendiente).

## Instalador USB

Mismo mecanismo que el de AAPlugin: el CIC ejecuta `/fs/usb0/copie_scr.sh`
(codificado con `tools/encdec_sh.py`) al insertar el USB con el CIC ya arrancado.
Fuente: `packaging/installer/copie_scr.plain.sh`; `build.py` genera `out/pkg/usb/` y
`out/CFW-<versión>-usb.zip` (extraer en la raíz de un FAT32).

```text
copie_scr.sh        instalador codificado
LEEME.TXT
CFW/                CFW.so CFW.xml CFW.manifest runtime.so pkg.sh cfwtool cfwsplash
plugins/            lvgl-demo, native-demo (se instalan luego desde Apps)
```

Pasos: copia `runtime.log`, `pkg.status` y `autostart.fail` al USB (`CFWLOGS/`);
instala solo lo que difiere (comparación byte a byte con `cfwtool verify`, copia
`.new`, verificación y `mv`): `runtime.so` y `pkg.sh` en `/mnt/hbdebug/cicfw`, `CFW.*`
en `/mnt/EFS_RO/Hmi/data/ro/Plugins/CFW` (remontando la flash rw y de nuevo ro) y
`CFW.xml`/`.manifest` en `/mnt/hbuser/*/ro/Plugins/CFW` si existe. Antes de cambiar
la flash comprueba `df -k` (mínimo 64 KiB libres; sin df legible sigue con aviso) y
guarda la versión anterior en `CFWBACKUP/<n>/`. Reinicia (`cfwtool sysreboot`) solo
si algo cambió. Informe: `CFWINSTALL.TXT` en el USB. No toca AAP ni otros plugins.

Desinstalar: archivo vacío `CFW/uninstall` en el USB (copia de seguridad, borra
flash, alt y runtime; conserva `apps/` salvo que exista también `CFW/uninstall_apps`).
Requiere REMOTE_HMI activo, igual que AAPlugin.

Pantalla de progreso: `CFW/cfwsplash` es el binario LVGL (`cicfw-gfx`) en modo
`--progress /tmp/cfw_progress --owner /tmp/cfwsplash.owner`, sobre el layermanager
como `aapsplash`. El instalador escribe `"<pct> <TEXTO>"` o `"ERR <texto>"`; el splash
sale solo 4 s después de 100 o ERR (o 30 s sin archivo, 20 min como máximo). Antes de
reiniciar o al salir, el instalador espera al splash y, si dejó su archivo de dueño,
devuelve la pantalla al HMI con `cfwsplash --restore`. Sin `build_gfx.py` previo el
paquete sale sin splash (aviso en build). Probado solo en host (render LVGL real del
splash y script con un splash falso).

## HDD

```text
/mnt/hbdebug/cicfw/
  runtime.so                     # hoy ruta fija (Tarea 1)
  pkg.sh, pkg.status, pkg.lock   # instalador de plugins
  active                         # futuro: ID release, leído antes de cargar runtime
  releases/0.1.0/libcicfw.so     # futuro
  apps/<id>/active               # versión activa del plugin
  apps/<id>/<version>/plugin.ini # copia de /plugins/<id> del USB
  apps/<id>/<version>/...        # ejecutable (exec) o .so (native)
  services/
  config/
  logs/
```

No escribir PRG ni logs en flash. Logs HDD desactivados por defecto y limitados
cuando se activan. Configuración separada de directorios de release inmutables.

Instalación: obtener df actual, identificar particiones, inventariar archivos y hacer
backup; verificar capacidad y margen real; copiar paquete, verificar lectura/hash y
remontar RO. No borrar archivos BMW ni el plugin AA para obtener espacio.

Actualizar runtime: preparar release nuevo, verificar hashes/ABI/arquitectura,
escribir active.tmp, cerrar y renombrar a active dentro del mismo filesystem;
sincronizar con las primitivas disponibles en QNX y verificar readback. Reiniciar HMI.
La atomicidad frente a pérdida eléctrica debe ensayarse; rename no garantiza por sí
solo durabilidad. La versión ya cargada se mantiene hasta el reinicio.

Rollback: restaurar active anterior y reiniciar. Si falta HDD o runtime: UI básica
local; restaurar desde USB sin reinstalar flash. Para retirar el framework: restaurar
el inventario previo de su directorio CFW y reiniciar, conservando el resto de plugins.
Todos estos pasos son procedimientos propuestos, no un instalador ejecutable.
