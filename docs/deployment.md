# Instalación y recuperación de CFW

Consultar la [guía operativa de 0.8.5](hmi-validation.md) y el [historial](historial.md) antes de usar un paquete antiguo.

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

## Flash y carga

En `/mnt/EFS_RO/Hmi/data/ro/Plugins/CFW/` se instalan `CFW.so`, `CFW.xml` y
`CFW.manifest`. El manifiesto usa la vista `/usr/Hmi/data/ro/Plugins/CFW/`.
El gestor proporciona un [conector local](abi/hmi-plugin-resources.md) a la aplicación.
El recibo 0.8.5 suma 11 796 bytes. Comprobar el espacio real aparte.

El bootstrap abre `/mnt/hbdebug/cicfw/runtime.so` al recibir foco de Apps
o solicita su carga diferida. Ver [autoarranque](plugins.md#autoarranque-autostart1).
El selector de versiones del runtime quedó como propuesta. El selector `active`
vigente pertenece a cada plugin.

## Evidencia histórica de carga

Historial en IDEmu: el runtime se cargó sin reiniciar HmiMain tras aportar las rutas,
`attach` una vez y `open` repetido; el runtime rellena la lista `raListModel` 103 y
recibe la fila elegida (Parcel `u16 acción + u32 fila`). Rutas respaldadas en RAM o
en `/mnt/HBpersistence` (esto último rompe la NOR emulada con archivos grandes): no
valida un HDD ni su persistencia. Recetas en `out/prepare_*_test_boot.py` (enganche
temporal de coding; restaurar `ifs.bin` después).

El XML reducido mencionado en los planes iniciales no se distribuye.
La versión actual incluye una descripción compartida con 14 modelos de petición
de datos. La carga histórica de la lista no valida el nuevo estado 30.

## Instalador USB

Mismo mecanismo que el de AAPlugin: el CIC ejecuta `/fs/usb0/copie_scr.sh`
(codificado con `tools/encdec_sh.py`) al insertar el USB con el CIC ya arrancado.
Fuente: `packaging/installer/copie_scr.plain.sh`; `build.py` genera `out/pkg/usb/` y
`out/CFW-<versión>-usb.zip` (extraer en la raíz de un FAT32).

```text
copie_scr.sh        instalador codificado
LEEME.TXT
CFW/                CFW.so CFW.xml CFW.manifest runtime.so pkg.sh cfwtool y splash opcional
                    libcicfw-gfx.so libcicfw-lvgl8.so.1 libcicfw-ui.so.1 LVGL-LICENCE.txt
plugins/            lvgl-demo, native-demo (se instalan luego desde Apps)
```

Al insertar el USB se exportan los logs y, si existen, `pkg.status` y
`autostart.fail`. Con `CFW/logs_only` el proceso termina aquí. La instalación
compara los archivos con `cfwtool verify`, copia y verifica los cambios en HDD
(incluidas las bibliotecas compartidas y licencia indicadas abajo) y coloca `CFW.*`
en `/mnt/EFS_RO/Hmi/data/ro/Plugins/CFW` (remontando la flash rw y de nuevo ro) y
`CFW.xml`/`.manifest` en `/mnt/hbuser/*/ro/Plugins/CFW` si existe. Antes de cambiar
la flash comprueba `df -k` (mínimo 64 KiB libres; sin df legible sigue con aviso) y
guarda la versión anterior en `CFWBACKUP/<n>/`. Reinicia (`cfwtool sysreboot`) solo
si algo cambió. Informe: `CFWINSTALL.TXT` en el USB. No toca AAP ni otros plugins.

Para retirar CFW, el marcador `CFW/uninstall` solicita copia de la flash previa
y retirada de flash, copia alternativa y runtime. Por defecto conserva apps,
datos y logs. **Añadir también `CFW/uninstall_apps` elimina todo el directorio
`/mnt/hbdebug/cicfw/`**, incluidos los datos persistentes y registros. La copia
de flash no los recupera. Revisar `CFWINSTALL.TXT` y los indicadores de error
aunque se produzca un reinicio.

Pantalla de progreso: `CFW/cfwsplash` es el binario LVGL (`cicfw-gfx`) en modo
`--progress /tmp/cfw_progress --owner /tmp/cfwsplash.owner`, sobre el layermanager
como `aapsplash`. El instalador escribe `"<pct> <TEXTO>"` o `"ERR <texto>"`; el splash
sale solo 4 s después de 100 o ERR (o 30 s sin archivo, 20 min como máximo). Antes de
reiniciar o al salir, el instalador espera al splash y, si dejó su archivo de dueño,
devuelve la pantalla al HMI con `cfwsplash --restore`. Sin `build_gfx.py` previo el
paquete sale sin splash (aviso en build). Probado solo en host (render LVGL real del
splash y script con un splash falso).

## HDD

```
/mnt/hbdebug/cicfw/
  runtime.so
  libcicfw-gfx.so
  libcicfw-lvgl8.so.1
  libcicfw-ui.so.1
  LVGL-LICENCE.txt
  pkg.sh
  pkg.status, pkg.lock            estado y bloqueo de operaciones
  autostart.fail                  contador temporal de arranques
  apps/<id>/active                versión seleccionada
  apps/<id>/<version>/plugin.ini  junto al ejecutable o biblioteca del plugin
  data/<id>/                      almacenamiento independiente de la versión
  logs/framework.log
  logs/<id>/plugin.log
```

El runtime inicia el logger al hacer attach. Los ficheros acumulan sesiones.
El instalador exporta `CFWLOGS/framework.log` y `CFWLOGS/<id>/plugin.log`.
Solo si falta el log moderno del framework busca el antiguo `runtime.log`.
Los destinos se reutilizan. Archivar cada recogida antes de repetirla.

## Recuperar una instalación

Si un módulo impide el arranque, usar el [bloqueo de autoarranque](plugins.md#autoarranque-autostart1).
Si falla una actualización, conservar el informe y la copia de flash. Verificar
por separado HDD, flash y copia alternativa. El instalador puede haber actualizado
el HDD antes del fallo de flash. Seguir el [procedimiento de recuperación](hmi-validation.md#fallo-de-actualización).
No mezclar el XML de una versión con el bootstrap de otra.
