# Instalación y recuperación propuestas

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
app no-AA está sin verificar. La flash ocupa hoy 7379 B (recibo de build, no df real).
No importar Etch ni rutas ID5 del NBT. La variante con override ro requiere
comprobar la ubicación real del descriptor y manifiesto antes de instalar.

## Tarea 1 (prueba de coche, provisional)

El bootstrap actual carga una ruta fija `/mnt/hbdebug/cicfw/runtime.so` (runtime de
prueba) y el probe escribe `/mnt/hbdebug/cicfw/probe.log` (attach, open, `disp k id`,
shutdown). El selector `active`/`releases` de abajo sustituye esa ruta en Tarea 3.
Tras una apertura correcta el bootstrap muestra `Runtime cargado`, sustituyendo
el mensaje anterior si antes faltaba el archivo. Prueba en IDEmu: el runtime se
cargó sin reiniciar HmiMain después de instalar las rutas, registró `attach` y
`open`, el botón Prueba generó `disp 1 0110`, y una segunda apertura registró
otro `open` sin repetir `attach`. Las rutas se respaldaron en RAM mediante
enlaces del path manager; esto no valida un HDD ni su persistencia.
Desde 2026-12-03 el bootstrap también abre el runtime al recibir el foco del
estado Apps, sin pulsar Abrir (que queda como reintento manual). El runtime de
prueba rellena la lista `raListModel` 103 con tres filas y registra la fila elegida
(`disp 1 111 len=6 006f0000000N`). Probado en IDEmu tras reinicio con el enganche
temporal de coding de `out/prepare_list_test_boot.py` (ifs restaurado después).
El USB de prueba llevará dos XML: completo (14 data request models) y seguro (sin los
4 tipos solo vistos en el binario: acceleration, mileage_in_km, tankrange, vin), por si
HmiMain rechaza el completo y `Apps` no aparece en el menú. Instalador: pendiente.

## HDD

```text
/mnt/hbdebug/cicfw/
  active                         # ID release, leído al abrir antes de cargar runtime
  releases/0.1.0/libcicfw.so
  apps/<id>/active
  apps/<id>/<version>/module.ini
  apps/<id>/<version>/module.so
  apps/<id>/<version>/resources/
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
