# Matriz de validación

> **Rama feature/native-hmi.** La [guía de entradas directas](rutas-hmi.md) describe la variante sin Apps. Las menciones a Apps corresponden al paquete estándar o a pruebas anteriores. En el laboratorio actual CFS inicia la carga en segundo plano y los plugins se gestionan desde Ajustes CFW.

[Laboratorio de XML independientes en IDEmu](hmi-lab.md). Dos instancias BMW verificadas al arranque. Alta en caliente pendiente.

[Recibo, límites de las pruebas y protocolo de aceptación de 0.8.5](hmi-validation.md). Las fechas de la tabla identifican builds anteriores.

Ninguna puerta de coche pasada. Columna Estado: evidencia de build, host y las
pruebas expresamente identificadas como QNX emulado (IDEmu).

| Puerta | Evidencia requerida | Qué no demuestra | Estado |
|---|---|---|---|
| ABI/build | ELF SH4 LE 32 bits, exports, offsets 12/16, descriptor 20 B, dependencias | arranque en otras variantes | build OK 2026-12-03 (receipt, check_elf); carga nativa en emulador |
| Presupuesto | bytes stripped y ocupación real de flash; df actual | caber en otros CIC | 8753 B en build 2026-12-03 (con carga en segundo plano); df real pendiente |
| Factory | app nativa válida y sin updateModel prematuro | todas las transiciones HMI en vehículo | Apps (lista + etiqueta, sin botones) en QNX emulado; runtime cargado por foco del estado Apps (emulado); coche pendiente |
| HDD ausente | arranque frío, pantalla básica, resto HMI operativo | persistencia/latencia de un HDD | QNX emulado: fallback y reintento sin reiniciar tras aportar runtime mediante RAM; coche pendiente |
| Runtime incorrecto | rechazo ABI y fallback; sin callbacks parciales | aislamiento de código malicioso | tests host; coche pendiente |
| Lista nativa | DataTable/Parcel CIC, selección y refresco en coche | creación arbitraria de estados | QNX emulado 2026-12-03: 3 filas de texto desde el runtime y selección (Parcel `u16 acción + u32 fila`) verificadas; refresco, lista vacía y coche pendientes; ver abi/cic-sh4.md |
| Plugins USB | instalar, actualizar, borrar, `« Volver`, etiqueta solo errores | durabilidad del HDD | QNX emulado 2026-12-03: instalar lvgl-demo, repintado por `post`, abrir y borrar (fallo parcial por NOR emulada, corregido en `pkg.sh`); `« Volver`, borrado robusto y actualización solo host; coche pendiente |
| Módulos native | carga dlopen en HmiMain, filas, selección, terminalUI 20 y teclas 112, reinicio tras native nuevo/actualizado, autoarranque al encender con contador de fallos | aislamiento (no lo hay) | tests host (`test_modules`, `test_loader` attach sin open, `autostart` en plugin.ini, menú de reinicio) y build SH4; `post` desde hilo propio, emulador y coche pendientes |
| Ciclo de vida | abrir/cerrar/MENU/volver, servicio caído, reinicio | hot unload | host; QNX emulado: attach único y open repetido; cierre nativo/vehículo pendiente |
| Instalador USB | instalar, actualizar con copia de la flash anterior, sin cambios = sin reinicio, flash llena, desinstalar | ksh real del CIC, montajes, df y remontaje rw de EFS_RO | tests host (`test_installer.py`, bash con rutas, mount y df falsos, splash falso; render real del splash en `build_gfx.py --host-test`); coche pendiente |
| Rollback | activar versión anterior y reiniciar sin cambiar flash | durabilidad a corte eléctrico | no iniciado |
| Trampolines/eventos | acción reservada -> dispatch del runtime; data updates con perfil que exporte addDataUpdateHandler | semántica de cada Parcel | acción 110 (antiguo botón Prueba) y lista 111 verificadas en HMI emulado; 112 (terminalUI) solo host; sensores y coche pendientes |
| XML reservado | `Apps` visible con XML completo; si no, con XML seguro | uso real de cada modelType | check_xml y pantalla XML completa en QNX emulado con REMOTE_HMI=aktiv; coche pendiente |
| LVGL autónomo | demo real en memoria, límites/stride/BGRA/RGB565, alternancia VFB/fallos, ELF SH4 ejecutable | visibilidad, fluidez o recuperación en vehículo | host/build OK; QNX emulado 2026-12-03: dibujo RGB, SID 66/67, salida normal rc=0, exclusión y SIGTERM con limpieza; coche pendiente; ver gfx-lvgl.md |
| SDK3 externo | proveedor público, capacidades key/foco, cola de salida y datos persistentes | disponibilidad de WithMap en cualquier perfil ni secuencia física | tests C host y SH4; foco campo4 estático; emulador/coche pendientes; ver sdk/gfx-input.md |
| Logging SDK4 | identidad del plugin, salida de proceso en el mismo log, copia repetible de dos plugins sin instalar ni reiniciar | captura y exportación del HDD real | cobertura host del contrato y de la copia en el instalador; coche pendiente |

Pruebas host para validadores y secuencias de callbacks con mocks; no emular clases
BMW inventando layouts. Pruebas ELF separadas de tests host. Recibos de coche con
firmware/perfil, hashes de artefactos, espacio antes/después y observación exacta.

2026-12-04: `test_modules` verifica la primera negociación de capacidades antes
del autoarranque y que una publicación posterior no reinicia módulos. No demuestra
la secuencia física de teclas/foco en vehículo.

Captura histórica: `../04_analysis/usb_results/2026-11-03_trial_v3_hmi_identity_failure/space.txt`
línea 15 EFS_RO: total 65024, usado 63973, libre 1050, uso 99%. Línea 7 hbdebug:
total 337264, libre 320586. Unidades interpretadas como KiB; conservar salida original.
Es evidencia histórica, no capacidad libre actual ni presupuesto autorizado a consumir.

## LVGL compartido — CFW 0.7

`test_lvgl_sdk.py`: SDK alterado y rutas fuera de raíz rechazados; otra plataforma
queda invalidada si cambian las entradas del proveedor. Instalador probado con
LVGL compartido: instalar, repetición sin cambios y desinstalar conservando apps.
Build SH4 incluye biblioteca real en HDD/USB y SDK exportable. No validado en coche.

## SDK para agentes — CFW 0.8

Pruebas de componentes con LVGL compartido y selección/modal/BACK a 800/1280.
Instalador: UI compartida instalada/desinstalada junto al framework, sin instalar
apps automáticamente. La validación del kit extraído genera una app nueva,
ejecuta preview real y compila/empaqueta SH4 fuera del checkout.
Los recibos finales se anotan en el plan `2026-12-04-agent-sdk.md`.
Nada de ello sustituye pruebas de cargador QNX, mando físico o vehículo.

## HMI 0.8.5

build.py comprueba enlaces XML y presupuesto de flash. test_modules simula el host
y comprueba la demo con y sin capacidad, título de pista, pausa y selección.
En CIC abrir Demo native > Probar HMI BMW. Comprobar lista, controles, ayudas,
cambio de pista, pausa, repetición y vuelta por Volver y por Back. Reabrir y comprobar
que Pantalla completa conserva sus teclas. Contrastar acciones 113..117 y pista
en el log del plugin. Una llamada enviada no acredita el resultado visual.

## Reproductor de laboratorio

[Variantes y resultados en IDEmu](player-lab.md). Los tests host comprueban referencias XML y generación del PNG. Registrar por separado aparición en el menú, imagen, posición, respuesta del botón y cambio de pista.

## Catálogo de CIC HIGH en host

`python tests/host/test_cic_resources.py` con Pillow pasó las dos pruebas de decodificación e integridad. Sin Pillow se omite la decodificación. Para repetir la [extracción](recursos-cic.md) sobre el mismo firmware, compara ambos CSV de out/cic-catalog con sus homólogos de docs. Deben coincidir los 2.821 IDs, 2.707 combinaciones únicas, 60 usos explícitos y 45 reglas. Ningún ID explícito quedó sin imagen.

En Chrome local sin interfaz se verificaron búsqueda por ID, paginación, filtro del reproductor y salto de regla a icono. Para revisar a mano busca 57025, confirma el dibujo de reproducción y abre la entrada activa de Multimedia en la tabla de componentes. Debe resolver 56974. Esta validación cubre el catálogo local. Para resultados del HMI consulta [Sonora](player-lab.md).

## Menús por plugin y gestión de instalaciones (primera variante con Apps)

Procedimiento en [rutas HMI](rutas-hmi.md). Los dos ZIP SH4 pasaron los controles ELF. La suite host incluye `test_routes.c` para selección por ID, versión mínima, aislamiento de gestión, bloqueo de operaciones, actualización, borrado y reinicio. `test_routes_lab.py` verifica destinos, atributos XML, manifiestos, hashes y la versión activa del módulo. En un directorio temporal del PC ejecuta además el pkg.sh extraído del ZIP con dos versiones consecutivas y una eliminación. Se comprobaron contenido, puntero active, retirada de la versión antigua, estado y liberación del bloqueo.

En IDEmu con REMOTE_HMI activo, CFS.so, CFW.so y R00.so quedaron mapeados con una única routes.so. Los destinos BMW Ajustes e Info vehículo permanecieron grises. El control Multimedia sí mostró Ajustes CFW, Apps y Demo native. Desde Ajustes CFW se abrió Instalar y gestionar apps y se seleccionó Demo native hasta ver Borrar y Volver. Se mostró Sin USB de aplicaciones. Si el foco cae en la etiqueta de estado, girar una posición hacia arriba para seleccionar la lista. La prueba usó alias de lectura sobre EFS_RO. No se pulsó Borrar en el HMI ni se validó escritura en disco QNX o vehículo.

Al cambiar de Ajustes CFW a la entrada independiente Demo native en el control Multimedia, la página del módulo apareció directamente. Se giró el selector hasta Sumar 1 y el contador pasó de 0 a 1. Tras la primera interacción apareció también Probar HMI BMW. La disponibilidad de esa acción depende de las capacidades notificadas por el bootstrap tras la apertura.

## Menús por plugin sin Apps

El perfil de control generado con `python tools/build_routes_lab.py --control` mostró Ajustes CFW, Demo native y Demo exec como entradas hermanas en CD/Multimedia, sin Apps. En el arranque en frío de IDEmu se comprobaron CFS.so, R00.so, R01.so y una sola routes.so cargadas antes de entrar en Ajustes. Se confirmó la ausencia inicial de `/tmp/cfw-exec-demo.ok`. Tras seleccionar Demo exec, girar una posición hacia arriba y pulsar Abrir Demo exec, apareció Lanzamiento solicitado y `cat /tmp/cfw-exec-demo.ok` devolvió `Demo exec OK`. Este último paso demuestra ejecución del binario SH4. La etiqueta de lanzamiento por sí sola solo indica que el shell aceptó la solicitud.

La suite host pasó con el acceso Abrir en las opciones de la app instalada, incluyendo validación de versión mínima. Los cuatro tests del generador pasaron con ambos ZIP, el mapeo de Apps a Multimedia y las dos clases de plugin. Esta imagen no prueba la creación de nuevas entradas BMW en caliente ni el arranque de un módulo con autostart=1.
