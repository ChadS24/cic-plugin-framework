# Build, pruebas y preview

Usa el SDK fijado por el proyecto. `SDK` y `PROJECT` representan las rutas que
elegiste al [crear el proyecto](quickstart.md); entrecomíllalas si tienen espacios.

```text
python SDK/cfw.py check --project PROJECT --target host
python SDK/cfw.py preview --project PROJECT
python SDK/cfw.py check --project PROJECT --target sh4
python SDK/cfw.py build --project PROJECT --target sh4
python SDK/cfw.py package --project PROJECT
```

`check` valida integridad, proyecto y herramientas del destino elegido. El SDK se
localiza desde el script; ejecutarlo desde otro directorio no selecciona otro
SDK. No cambies `sdk.lock.json` ni regeneres hashes para ocultar una discrepancia.
Usa un SDK íntegro y compatible, o acuerda explícitamente su actualización.

## Host y preview

`preview` ejecuta la interfaz real contra las bibliotecas host y produce capturas
a 800×480 y 1280×480 con una secuencia reproducible de entrada. No necesita una
ventana interactiva. Inspecciona ambas capturas: textos legibles, valores y unidades
sin solaparse, selección/foco visibles y diálogo dentro de pantalla. Una captura
correcta no prueba por sí sola el comportamiento de BACK o recuperación.

Conserva los resultados de esta matriz y añade casos específicos de la app:

| Caso | Resultado esperado |
|---|---|
| Giro/PUSH | Selección visible; activación de la fila esperada |
| Lista vacía y extremos | Sin activación ficticia ni selección fuera de rango |
| Release y giro con 0 pasos | Sin acción |
| Evento con muchos pasos | Trabajo acotado, sin bloqueo |
| Izquierda/derecha | Pestaña o selección modal correctas |
| Abrir confirmación | Foco inicial en Cancelar |
| PUSH en cada opción | CONFIRM/CANCEL con efectos distintos |
| BACK con modal | Cancela; no sale de la app |
| BACK con vista secundaria | Vuelve al contenido principal |
| BACK en principal | Solicita salida a Apps |
| Dato inválido/caducado | Ausencia explícita, sin aparentar cero medido |

El ejemplo compilado está en [app.c](../templates/graphical/app.c). Los casos de
la biblioteca que no exponga tu pantalla deben verificarse con un ensayo host
específico; no afirmes haberlos probado solo porque exista un preview.

## SH4 y límites de validación

Configura `QNX_HOST` y `QNX_TARGET` para QNX 6.3 SH4. El build compila las fuentes
del plugin; no compila de nuevo LVGL ni requiere fuentes privadas. Debe enlazar
contra el conjunto coherente de cabeceras y bibliotecas del SDK.

`package` verifica los binarios y contratos antes de emitir la entrega. Revisa
arquitectura SH4 little-endian, dependencias y RPATH `/mnt/hbdebug/cicfw`.
Solo el renderer depende de UI/LVGL; módulo y recuperador conservan su independencia.
El SONAME de UI es `libcicfw-ui.so.1`. En Linux el SDK contiene la biblioteca
compartida host; Windows usa `cicfw-ui.dll` y `libcicfw-ui.dll.a`.

Antes de declarar completa una modificación de infraestructura, ensaya además
pérdida/retorno de foco durante arranque/cierre y muerte del renderer, incluyendo
recuperación sin UI/LVGL. Describe el entorno y el método usado; si no puedes
ejecutar esa prueba con el SDK disponible, regístrala como pendiente.

La entrega indica comandos ejecutados, resultado, rutas de capturas/ZIP/recibo y
limitaciones. Separa **host**, **build SH4**, **emulador** y **vehículo**. Solo marca
un nivel si tienes evidencia de esa ejecución; construir SH4 no equivale a
ejecutar el plugin en QNX ni en coche.
