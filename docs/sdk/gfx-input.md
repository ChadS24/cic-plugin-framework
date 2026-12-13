# SDK3: aplicaciones gráficas externas

Base histórica de CFW 0.7, ABI de framework 3 y módulo V1. Consultar el [historial](../historial.md) para las ampliaciones de 0.8.3 a 0.8.5.
Estado: tests host y build SH4; no prueba de emulador/vehículo de estas novedades.

## Consumo y propiedad

Las apps residen en repositorios propios y distribuyen solo su plugin CFW. Compilan
contra `include/cicfw/module.h` y `include/cicfw/gfx.h`, con revisión del SDK fijada.
No copian el backend privado ni enlazan clases BMW. `plugin.ini` declara
`min_framework=3`; comprobar además `host->struct_size` y capacidades reales.

`CicFwHostV1` añade al final:

- `capabilities`: bits `CICFW_HOST_CAP_KEY` y `CICFW_HOST_CAP_VISIBILITY`.
- `gfx_library`: ruta absoluta `/mnt/hbdebug/cicfw/libcicfw-gfx.so`.
- `request_leave_fullscreen(ctx)`: opcional; productor thread-safe que solo encola
  en un mutex privado, sin tomar el mutex del runtime ni invocar HMI. El consumidor
  mediante `PluginApp::post` recoge cada 100 ms y solicita el retorno al HMI.
  Es NULL si no se pudo programar ese consumidor. El módulo revoca sus callbacks
  prestados antes de retornar de shutdown; sus workers nunca retienen host después.
- `data_dir`: `/mnt/hbdebug/cicfw/data/<id>`, estable entre versiones. El instalador
  crea `data`; la app crea su subdirectorio fuera del hilo HMI. Actualizar o borrar
  una app no borra sus datos. La desinstalación explícita de todo CFW con
  `uninstall_apps` sí borra el árbol completo, incluidos datos.

## Entrada y visibilidad

El bootstrap publica las capacidades tras attach/open. El runtime espera esa
primera negociación antes de autoarrancar módulos, incluso si las capacidades
son cero. Sus `init` reciben así el SDK definitivo. Las publicaciones posteriores
actualizan capacidades sin repetir el autoarranque.

`CICFW_MOD_EV_KEY=4`: `id=key`, argumento prestado `CicFwKeyEventV1`
(`struct_size`, `key`, `steps`, `pressed`). El argumento NO es un Parcel BMW;
no llamar `parcel_bytes` para este evento. Las teclas conservan los códigos CIC:
BACK2, PUSH8, UP9, DOWN10, LEFT11, RIGHT12, CW13, CCW14.

`CICFW_MOD_EV_VISIBILITY=5`: `id=0/1`, argumento NULL. Se reenvía el foco real
del terminalUI, no una inferencia temporal. La app cede el overlay al perder foco;
no reafirma la capa ni interpreta cada callback como un toggle. Al volver a Apps
el runtime envía también hidden y conserva el evento FOCUS3 heredado.

El bootstrap resuelve opcionalmente los dos `addHandlerWithMap`, lookup const y
Variant::type. Faltan en algunos perfiles C13/2010: no son imports obligatorios del
loader. Sin ellos no se publican KEY/VISIBILITY; una app que los necesite debe
explicar incompatibilidad, no capturar ni adivinar Parcel. Los módulos antiguos
siguen recibiendo los eventos raw; los normalizados solo van al dueño del fullscreen.

Evidencia estática local HmiMain 9283417A:

- `CTerminalUIApp::onTUIFocusEvent` 0x08e2f250: clave 4 en 0x08e2f270;
  obtiene uint32 por 0x08e3213c -> 0x08e329a4 y lee palabra en 0x08e2f28a.
  Se aceptan Variant16 uint32 o Variant19 bool, solo valor 0/1.
- Teclas: campos 11 uint32, 12/13 bool. Código=field11&65535, pasos=field11>>16.
  Consumidor de fábrica 0x08e301b4 invierte field12 para pressed (TST/MOVT).
  No se inventan pasos para giros con contador cero. Long-release se descarta.
  La ruta de AA actual usa otra polaridad; no se ha modificado ni se toma su
  comentario como prueba del consumidor nativo. Secuencia física pendiente.

## Biblioteca gráfica, proceso separado

Resolver `CICFW_GFX_QUERY_SYMBOL` con dlopen(host->gfx_library) en el renderizador.
Validar `abi_major=1`, `struct_size>=sizeof(CicFwGfxV1)` y callbacks no NULL.
Nunca cargar el proveedor en HmiMain. No depende de LVGL: cualquier renderizador
que entregue BGRA8888 puede usarlo. Todas sus llamadas en un solo hilo.

- `open(&ctx,&w,&h)`: adquiere `/tmp/cicfw-gfx.lock` de forma exclusiva y devuelve
  dimensiones reales. No muestra la capa hasta la primera presentación.
- `present(ctx,bgra,stride)`: cuadro completo BGRA8888, stride>=w*4 y <=1 MiB.
  Copia memoria prestada antes de devolver; GF gestiona buffers y conversión.
- `close(ctx)`: restaura HMI y libera recursos; invalida ctx incluso al fallar.
  Si no se acredita limpieza, conserva bloqueo/recibo para recuperación.
- `restore()`: otro proceso solo puede recuperar un propietario muerto con recibo
  válido. Se serializa con `/tmp/cicfw-gfx.recovery`; no revoca un PID vivo.

CID301, bloqueo y recibo son compartidos con la demo LVGL para evitar overlays
simultáneos. Un fallo sin recibo válido no autoriza retirar la capa de otro proceso.
Queda una ventana entre tomar bloqueo y registrar/escribir recibo: una muerte ahí
exige inspección manual. No eliminar bloqueos si no se ha descartado renderer activo.

## Verificación

`python tools/run_host_tests.py`: normalización/extracción Map, foco0/1, cola concurrente,
publicación de campos/capacidades, copia stride, colisión, recuperación y errores.
`python tools/build.py`: bootstrap/runtime/proveedor SH4, SDK en HDD y USB, ELF y
presupuesto de flash. No ejecuta ni instala en coche. Validar pérdida/retorno de
foco, mando real, muerte del renderer y recuperación en QNX/coche antes de aceptación.

LVGL compartido de CFW: [contrato y SDK](lvgl.md). El proveedor de píxeles sigue siendo independiente de LVGL.
