# Demo autónoma LVGL / CIC SH4

Estado: desarrollo local, con prueba en QNX emulado (2026-12-03).
Ninguna prueba de vehículo del nuevo ejecutable.
Sin menú CFW, entrada iDrive, diagnóstico ni instalación en flash. No ejecutar a
la vez que el splash de AA ni otro overlay. La primera prueba requiere CIC parado.

## Construcción reproducible

`python tools/build_gfx.py --host-test` compila LVGL real contra un framebuffer
en memoria y ejecuta la prueba de dibujo, animación y error de presentación.
`python tools/run_host_tests.py` comprueba límites de píxeles y ciclo de vida VFB.
`python tools/build_gfx.py` genera el ejecutable SH4 y `out/cicfw-gfx-demo.zip`.
El build original `python tools/build.py` sigue construyendo CFW por separado.

Se descarga LVGL **8.3.11**, commit
`74d0a816a440eea53e030c4f1af842a94f7ce3d3`, fijado en `tools/lvgl.lock.json`.
SHA256 del tar upstream:
`9a28236db180e5634c32acaef10ffaf242f2b52c71ad63db82f238b8b76a1936`.
La caché está en `out/deps`; se comprueba su hash antes de extraer cada build.
El SDK QNX 6.3 usa `uintfast32_t`; la configuración del port añade el alias C99
`uint_fast32_t` únicamente en QNX, sin modificar los fuentes upstream de LVGL.
Se empaquetan licencia MIT y revisión. No se distribuye firmware ni bibliotecas BMW.
Las bibliotecas de enlace son stubs exclusivamente de build, jamás de ejecución.

## Ejecutar y salir (manual)

Descomprimir el zip y copiar su carpeta `CICFW_GFX` a USB o HDD. No hay autorun.
Con consola CIC autorizada y el HMI ya cargado:

```sh
sh /fs/usb0/CICFW_GFX/run.sh 15
```

La demo muestra título, colores rojo/verde/azul y una barra animada. Duración
predeterminada 15 s, rango 1–60 s. Log: `/tmp/cicfw-gfx.log`. No reconoce BACK/MENU;
sale al cumplirse el tiempo o con SIGINT/SIGTERM. El launcher espera al renderizador
y ejecuta otra instancia `--restore` si queda el recibo de propiedad de esa ejecución
en `/tmp/cicfw-gfx.owner`. Se crea solo tras registrar cid 301 correctamente;
el cierre normal lo retira. Una colisión de registro nunca autoriza retirar la
capa de otro proceso. El rescatador rechaza recibos inválidos y PIDs aún vivos.
Si se mata el launcher con SIGKILL, el hijo conserva su temporizador y su cierre,
pero puede quedar el archivo de exclusión `/tmp/cicfw-gfx.lock`. Se crea con
noclobber (`set -C`); no necesita directorios en shmem ni la utilidad `dirname`.
Si se matan ambos, usar:

```sh
sh /fs/usb0/CICFW_GFX/restore.sh
```

El rescate automático y `restore.sh` necesitan ese recibo; no fuerzan la retirada
de una capa sin propiedad demostrada. Si falla el rescate, se conservan recibo y
bloqueo. Existe una pequeña ventana entre registro nativo y escritura del recibo:
una muerte justo ahí exige recuperación manual del CIC.

Solo tras confirmar que no queda ningún `cicfw-gfx` activo, retirar un bloqueo
obsoleto con `rm /tmp/cicfw-gfx.lock`. No retirar el bloqueo de una demo activa.
Si falla `--restore`, conservar log y recuperar mediante el procedimiento habitual
del CIC. Las llamadas nativas pueden bloquear; el temporizador no interrumpe una
llamada GF/lmgr bloqueada. No se ha medido ese comportamiento en vehículo.

## Adaptador privado y procedencia

Proceso aparte, displayable **301** (evita usar el cid 300 del splash). Conexión,
registro, GetVfb, blit GF completo a todos los buffers conocidos, UpdateVfb, nueva
consulta de VFB y presentación. Un buffer nuevo recibe la imagen completa antes
de la siguiente actualización. Hasta cuatro buffers; rechazo si excede el límite.
El **primer campo** del VFB es el SID principal. La implementación nativa de
`lmgrGetVfb` VA 0x1f2c copia la respuesta y comprueba ese primer campo contra -1
(0x1fc2–0x1fd4). El emulador devolvió `{66, -1, 10}`: SID 66 era 1280×480,
mientras que 10 correspondía a otra superficie pequeña. Los otros dos campos no
se interpretan como buffers de color. Las consultas tras UpdateVfb descubren los demás
buffers de color. Un SID actual no accesible aborta aunque haya buffers antiguos
en caché. Los formatos no soportados abortan sin mostrar la demo. La alternancia
real y la propiedad efectiva de superficies deben confirmarse en coche.

Declaraciones mínimas GF propias, contrastadas con la biblioteca CIC local:
`01_extracted/HIGH_ECE_USA/usr/lib/libgf.so.1`, SHA256
`d963af0f80995cded6a050275b9df06bd1e0f77c56f26bbe177bf7b37a10294a`.
`gf_surface_get_info` VA 0x12d40: sid +0, width +4, height +8, format +12,
stride +16, vaddr +20, paddr +24/+28, palette +32/+36 y flags +40.
No se copia el layout de documentación QNX posterior. Aserciones de compilación
exigen punteros SH4 de 32 bits y offsets vaddr/flags correctos.

`_gf_get_format` VA 0xce80: driver 0x20000005 -> GF BGRA8888 **0x1420**;
driver 0x10000003 -> GF RGB565 LE **0x1310**. Se aceptan esos destinos; otros
formatos se descartan. No se escribe en su `vaddr` ni se interpreta un supuesto
flag CPU: la superficie observada devolvió `flags=0x1028079`, sin el bit antes exigido.
Cada destino tiene un staging BGRA8888 en memoria propia, envuelto mediante
`gf_surface_attach` y transferido con `gf_context_set_surface`, `gf_draw_begin`,
`gf_draw_blit2`, `gf_draw_flush` y `gf_draw_end`. GF gestiona el acceso al destino
y la conversión de formato; no se presupone que su mapeo sea escribible por CPU.
Se validan SID, formato y dimensiones; el núcleo exige el tamaño exacto de pantalla.
Se liberan contexto, superficie de origen y memoria propia al retirar el destino.
Coste adicional: una imagen BGRA8888 por buffer conocido (hasta cuatro).
Canvas LVGL BGRA8888, buffer de dibujo parcial de 32 filas y reloj monotónico.
Todas las llamadas LVGL se hacen en un único hilo. No hay APIs BMW en el SDK público.

La secuencia lmgr toma como referencia técnica el splash local
`cic-aa-sensors/src/aapsplash/aapsplash.c`; el adaptador se implementa en este repo,
sin dependencia de enlace o ejecución de Android Auto. No se copia código de IDEmu.

## Pendiente de coche

- Confirmar ABI en el firmware instalado, dimensiones, formatos, stride y flags.
- Colores patrón, coherencia CPU/GF y ausencia de franjas al alternar VFB.
- Observar convivencia con HMI 60 s; no reafirmar periódicamente la capa por suposición.
- Salida normal, SIGTERM y SIGKILL del hijo con launcher vivo; verificar retorno HMI.
- Registrar FPS, CPU, RSS, logs y hashes. No hay rendimiento garantizado por el build.
- Integración futura: terminalUI/iDrive, foco, BACK/MENU, supervisor runtime y módulos.

## Evidencia QNX emulada (2026-12-03)

IDEmu, QNX 6.3.2 / SH little-endian, pantalla 1280×480 y GF 0x1420.
Se ejecutó en RAM el binario corregido (406844 B, SHA256
`8f10a7bc522172773ab4da6804a0e5dd429b87cb24a6c956ce75decbaa8de241`).
Se observó título, patrones rojo/verde/azul y barra de progreso animada. El backend
adjuntó los SID principales 66 y 67, ambos 1280×480, stride 5120,
flags 0x1028079, y transfirió la imagen mediante GF sin escribir sus vaddr.

La ejecución de tres segundos registró 12 presentaciones y `elapsed_ms=2994`;
no es una medida de rendimiento de coche ni de tiempo de pared de la emulación.
Una ejecución en primer plano terminó con código 0 y sin archivos lock/owner.
Con otra demo activa, el segundo launcher salió con código 1. SIGTERM al launcher
provocó el cierre del hijo, retorno al HMI y retirada de ambos archivos.
La captura local de la demo está en `out/emulator-lvgl-fixed.png`; el log de comandos
y resultados en `out/emulator-session.log` (artefactos locales ignorados por Git).

El menú nativo CFW, el runtime en HDD, la recuperación SIGKILL nativa y la
compatibilidad en vehículo no quedan validados por esta prueba gráfica.

El host también verifica que los campos secundarios señuelo quedan intactos, que un SID actual
inaccesible falla, y que el launcher recupera tras SIGKILL del hijo, respeta una
colisión, conserva el bloqueo ante rescate fallido y maneja TERM entre spawn y `$!`.
Una regresión reproduce `{SID, -1, metadata}` y otra ejercita el backend GF real
con mocks de sus llamadas nativas: copia mediante blit, sin escritura directa al
destino, propagación de error y liberación de recursos. El launcher se prueba sin
`dirname`, `mkdir` ni `rmdir` disponibles.
LVGL upstream emite un aviso al retirar su pantalla activa durante el cierre;
no es una prueba de error en el HMI ni se ha modificado upstream para ocultarlo.

Referencias: [LVGL 8.3](https://docs.lvgl.io/8.3/intro/index.html),
[release 8.3.11](https://github.com/lvgl/lvgl/releases/tag/v8.3.11),
[QNX surface info](https://www.qnx.com/developers/docs/6.4.1/gf/dev_guide/api/gf_surface_get_info.html).
[QNX surface attach](https://www.qnx.com/developers/docs/6.4.0/gf/dev_guide/api/gf_surface_attach.html),
[QNX blit2](https://qnx.com/developers/docs/6.4.1/gf/dev_guide/api/gf_draw_blit2.html).
La referencia QNX documenta precauciones de acceso CPU, no prueba el layout CIC.

## Modo splash del instalador (`--progress`)

`cicfw-gfx --progress <archivo> [--owner <ruta>]` pinta la pantalla de progreso del
instalador USB (título, barra y texto; barra roja con `ERR`). Relee la primera línea
del archivo cada 100 ms (`"<0..100> <TEXTO>"` o `"ERR <texto>"`, solo ASCII), sale 4 s
después de 100/ERR, tras 30 s sin archivo o a los 20 min, y devuelve la pantalla al
HMI al salir. El instalador lo copia como `CFW/cfwsplash`. Código: `src/gfx/splash.c`.
