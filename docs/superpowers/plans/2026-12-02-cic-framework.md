# CIC Framework Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox syntax for tracking. No implementation is authorized merely by the existence of this document.

**Goal:** Cargador CIC mínimo y aplicaciones autónomas cargadas desde HDD.

**Architecture:** Bootstrap en flash con pantalla básica. Runtime y SDK de módulos
en HDD; adaptador privado CIC y servicios fuera del hilo UI.

**Tech Stack:** QNX 6.3.x, SH4 little-endian, GCC 3.3.5, C/C++98, Python para herramientas host.

**Spec:** [Diseño](../specs/2026-12-02-cic-framework-design.md).

Este plan describe puertas en orden. Los contratos binarios exactos de las tareas
posteriores se congelan tras las pruebas de factibilidad de las dos primeras;
no implementar la segunda fase asumiendo resultados de coche inexistentes.

## Global Constraints

- Objetivo total flash: <= 16 KiB de archivos stripped, más medida de bloques reales.
- Cada nueva aplicación aporta cero archivos a EFS_RO.
- Punteros y unsigned int de 32 bits; SH4 little-endian.
- No se exponen detalles de layout de BMW a las apps.
- V1 no ofrece unload en caliente.
- No modificar ni reemplazar Android Auto en este trabajo.

## Review Focus

- HDD ausente o tardío: app base y HMI original continúan disponibles.
- Runtime con ABI incorrecta: no invocar callbacks ni dejar registros parciales.
- Cierre con tareas pendientes: no acceder a app ni instancias destruidas.
- Metadatos de app incorrectos: rechazar sin cargar ELF ni escapar de su directorio.
- Módulo ya cargado sustituido en HDD: sesión conserva código anterior hasta reiniciar.

## Mapa de archivos previstos (todavía no existen)

| Área | Archivos | Responsabilidad |
|---|---|---|
| ABI privado | `src/cic/cic_plugin_abi.h` | declaraciones mínimas CIC, fuera SDK público |
| Bootstrap | `src/bootstrap/bootstrap.cpp`, `packaging/flash/CFW.*` | factory, fallback y puente runtime |
| Build | `tools/build.py`, `tools/check_elf.py`, `tools/report_size.py` | reproducibilidad, ABI y presupuesto |
| SDK | `include/cicfw/runtime.h`, `include/cicfw/module.h` | contratos C versionados |
| Adaptador | `src/runtime/cic_ui.cpp`, `src/runtime/runtime.cpp` | host HMI y ciclo de vida |
| Catálogo | `src/runtime/catalog.cpp` | metadatos/selección HDD |
| Ejemplo | `examples/status/module.cpp`, `examples/status/module.ini` | consumidor mínimo SDK |
| Empaquetado | `tools/package.py`, `packaging/hdd/` | releases verificables sin despliegue automático |
| Tests | `tests/host/`, `tests/fixtures/`, `tests/elf/` | ABI propia, validadores, secuencias y ELF |

## Fase 1: probar los fundamentos

### Tarea 1: bootstrap CIC y runtime de prueba

Produce: paquete flash medido y runtime de prueba, sin catálogo ni diagnóstico.
Consume: descriptor/constructor/destructor documentados en `docs/abi/cic-sh4.md`.

- [x] Fijar `runtime.h`: descriptor C con major/size/capabilities/attach/shutdown;
  firmas sin tipos BMW, rechazo de major desconocida y descriptor truncado.
- [x] Escribir y ejecutar tests host del validador para esos rechazos, punteros
  obligatorios nulos y attach fallido; comprobar fallo antes de implementarlo.
  Hecho 2026-12-02: `include/cicfw/runtime.h`, `src/bootstrap/loader.{h,c}`
  (máquina de estados portable con dlopen inyectado: reintento si falta archivo,
  bloqueo tras ELF rechazado, sin dlclose), `tests/host/test_loader.c`,
  `tools/run_host_tests.py`. Solo host; sin cross-build ni coche.
- [x] Implementar bootstrap con app nativa siempre construida si es posible,
  XML con botón Abrir y fallback fijo; sin acceso a HDD ni updateModel en factory.
- [x] Trampolines: registrar en factory un handler por ID reservado de CFW.xml
  (acciones; eventos comp/ev y data update si el perfil los exporta), reenvío a
  `dispatch` del runtime solo en ATTACHED. Añadir `dispatch` a `CicFwRuntimeV1`,
  tests host de reenvío/ignorado y check ELF de imports opcionales vía dlsym.
  Hecho 2026-12-02: `src/bootstrap/reserved.h` (101 Abrir, 110-117 acciones, 230
  data update opcional), botón Prueba (110) en CFW.xml; probe registra `disp k id`.
  build.py verifica XML == reserved.h. Flash 6399 B. Pendiente coche.
- [ ] Cargar runtime desde handler de apertura, validar/attach y llamar open explícito;
  medir que no dependa de un evento de foco ya pasado. Probar reintento cuando falta
  archivo y bloqueo de reintento cuando ya se cargó un ELF incompatible.
- [ ] Probar attach fallido antes del compromiso y errores degradados después del
  primer handler; no depender de unregister. Mantener todos los ELF cargados.
- [x] Implementar un runtime de prueba que solo registra el evento de página.
- [x] Añadir checks ELF: SH4/32/LE, pluginAppInfo 20 bytes, create+12/destroy+16,
  dependencias sin stubs empaquetados y contador de bytes de flash <= 16384.
  Hecho 2026-12-02: `src/bootstrap/bootstrap.cpp`, `src/cic/cic_plugin_abi.h`,
  `packaging/flash/CFW.{xml,manifest}`, `src/runtime/probe.c` (log en
  `/mnt/hbdebug/cicfw/probe.log`), `tools/build.py`, `tools/check_elf.py`.
  Recibo de build: flash 5650 B (CFW.so stripped 4644 B). Solo build: pendiente
  latencia, arranque frío y fallback en coche. Dependencia MOST del manifest
  copiada de AAP sin verificar si es necesaria.
- [x] Ejecutar tests y cross-build; emitir recibo de tamaño sin afirmar prueba real.
- [ ] En coche autorizado: arrancar en frío con runtime presente, ausente e
  incompatible. Comprobar navegación original y fallback; anotar firmware/hashes.
- [ ] Medir latencia síncrona de active/dlopen en primera apertura con HDD frío; si
  perjudica navegación, revisar carga asíncrona antes de aprobar esta puerta.
- [ ] Si falla presupuesto o lifecycle, corregir esta tarea antes de continuar.

#### Evidencia de emulador, 2026-12-03 (no sustituye la puerta de coche)

- [x] Activar REMOTE_HMI en EEPROM virtual antes de arrancar HmiMain;
  Apps aparece con el XML completo y sus botones Abrir/Prueba.
- [x] Probar fallback por runtime ausente y aportar después el runtime mediante
  dos aliases del path manager respaldados en RAM, sin reiniciar HmiMain.
- [x] Verificar en el log nativo `attach`, `open`, `disp 1 0110`, `open`:
  callback del botón real y reapertura sin repetir attach.
- [x] Corregir el bootstrap para sustituir el fallback antiguo por
  `Runtime cargado` cuando una apertura posterior devuelve CICFW_OK.
- [ ] Confirmar el texto corregido con ese bootstrap en HmiMain emulado.

Los aliases son solo infraestructura del ensayo: no prueban HDD, durabilidad,
firma/codificación de coche ni shutdown del runtime durante destrucción nativa.
CFW.so corregido 5168 B; paquete de flash 7379 B. Contrato C sin cambios.

### Tarea 2: puerta de listas nativas y eventos CIC

Produce: demostración de lista con contenido variable y selección en hilo HMI.
Consume: bootstrap y runtime de prueba de tarea 1.

- [x] Contrastar símbolos DataTable/updateModel/Parcel y scheduling en firmware CIC;
  documentar layouts realmente observados, separando inferencias.
  Hecho 2026-12-03 (abi/cic-sh4.md): lista de 3 filas y selección en QNX emulado;
  foco del hmiState (addHandler tipo 1) carga el runtime al entrar. Scheduling
  asíncrono sin validar: las llamadas se hacen en el handler HMI.
- [ ] Crear fixtures para traducción de claves de app a IDs reservados y tests
  de selección vacía, selección fuera de rango y actualización del contenido.
- [ ] Definir `CFW.xml` genérico: listas/detalle, N raAction/raDataModel, un
  terminalUI con property 26, `vehicle.location` y actionEvent->hmiAction.
  Fijar N e IDs con medida de bytes (objetivo +1-2 KiB). Validar en coche que el
  terminalUI reservado recibe teclas sin módulo cargado (sin efectos).
- [ ] Implementar `cic_ui.cpp` para las plantillas fijas, sin importar vtable ARM.
- [ ] Validar en coche listas con 0, 1 y varios elementos, selección, BACK/MENU,
  vuelta a la app y actualización repetida. No ejecutar diagnóstico.
- [ ] Documentar resultado y límite de controles. Si falla la capacidad de listas,
  revisar diseño en vez de añadir botones por app en flash.
- [ ] Congelar contratos C V1 y límites exactos para la fase 2 después de superar
  ambas puertas. Actualizar contratos y este plan con firmas verificadas.

## Fase 2: runtime multiapp (se detalla tras las puertas)

### Tarea 3: catálogo y ciclo de vida

Produce: descubrimiento de módulos HDD y despachador con una instancia por app.
Consume: host UI y contratos congelados después de tarea 2.

- [x] Añadir pruebas host: traversal, ruta absoluta, archivo sobredimensionado,
  duplicado, ABI/capacidad incompatible y módulo inexistente; ninguna carga ELF
  en catálogo. Precisar límites en contracts.md antes del parser.
  Hecho 2026-12-03: `plugin.ini`, `catalog.c`, `test_plugins` (docs/plugins.md).
- [x] Implementar parser limitado y selección de versión; refresco de apps nuevas.
  Hecho 2026-12-03: menú Apps/Gestionar/Opciones, instalación USB con `pkg.sh`.
- [ ] Añadir pruebas de orden create/open/event/close/destroy, attach revertido,
  token de tarea invalidado y ninguna callback sobre app nativa destruida.
- [x] Implementar carga al abrir, librerías fijadas, cierre de suscripciones y
  guardia de apagado con vida hasta fin de proceso; prohibir dlclose en V1.
  Hecho 2026-12-03 (solo host): `module.h`, `modules.c`, `test_modules`; otra
  versión de un native ya cargado -> "reinicio pendiente" y fila "Reiniciar CIC".
- [x] Autoarranque de natives al encender (`autostart=1`): carga en segundo plano
  del bootstrap con `post`, contador `autostart.fail` y `cicfw-noautostart` en USB.
  Hecho 2026-12-03 (solo host y build); para la autoconexión de AA.
- [ ] Ejecutar tests host y checks ELF; revisar imports contra capacidades CIC.

### Tarea 4: app ejemplo, paquete y recuperación

Produce: app de estado instalada solo en HDD, actualizable con rollback.
Consume: catálogo y SDK de tarea 3; no requiere EDIABAS.

- [x] Crear ejemplo que publique lista y detalle mediante SDK, sin clases BMW.
  Hecho 2026-12-03: `examples/native-demo` (filas, pantalla completa, teclas).
- [ ] Añadir tests de paquete: solo CFW fijo en flash, módulos en HDD, ausencia de
  stubs/PRG/claves, hashes de readback y selección active válida/inválida.
- [x] Implementar empaquetado y recibo de releases. No desplegar automáticamente.
  Hecho 2026-12-03: instalador USB `copie_scr.sh` (como el de AA), zip de release,
  tests host; coche pendiente.
- [ ] Validar en coche: nueva app por HDD/refresco, reinicio para versión ya cargada,
  runtime ausente y rollback de active sin reescribir flash.
- [ ] Registrar tamaño real final, versión de firmware, logs y pruebas pendientes.

## Proyectos posteriores

### gfx LVGL (overlay por layermanager)

Diseño: sección "Proyecto posterior: gfx LVGL". El 2026-12-02 el usuario autorizó
adelantar el port/build con una demo autónoma en HDD. La integración con CFW y las
afirmaciones de compatibilidad siguen condicionadas a las puertas de coche.

- [x] Preparación local autónoma: LVGL 8.3.11 fijado, alias C99 para QNX 6.3,
  `src/gfx/` con adaptador privado GF/lmgr, pruebas de límites/VFB y render LVGL
  real en host; ejecutable SH4 y paquete manual con recuperación/recibo.
  Ver [plan de demo](2026-12-02-lvgl-demo.md) y [uso/validación](../../gfx-lvgl.md).

- [x] Paso 0: overlay lmgr en coche (aapsplash del instalador AA, cid 300, VFB doble
  buffer, restaurar {256}). Hecho en cic-aa-plugin PR #34, sin parpadeo.
- [ ] Paso 1: `src/gfx/lmgr.c` propio (connect/register/getvfb/update/show/restore),
  reimplementado a partir de lo aprendido en aapsplash, sin depender de cic-aa-plugin.
  Implementado y probado en host/build; checkbox abierto por validación de coche.
  Prueba coche: rectángulo con HMI en uso normal 60 s; registrar si 256 vuelve
  delante y con qué frecuencia; restauración tras SIGTERM/SIGKILL del proceso.
- [ ] Paso 2: port LVGL 8.3.11 con gnu99: flush a todas las superficies VFB,
  verificación de orden de píxel, tick con clock_gettime. Port local compilado;
  checkbox abierto por verificación de coche/rendimiento. Medir fps, CPU y RAM
  en coche con una pantalla demo; objetivo animación fluida sin afectar al HMI.
- [ ] Paso 3: entrada: teclas de terminalUI reservado -> runtime -> memoria
  compartida -> indev encoder LVGL. Tests host del protocolo de teclas.
- [ ] Paso 4: integración CFW: app nativa "Gráficos" lanza/vigila `cicfw-gfx`;
  BACK/MENU/foco/muerte del proceso restauran {256}. Prueba coche de ciclo completo.
- [ ] Paso 5: API de pantallas para módulos (relojes, gauges) sobre el proceso gfx;
  diseño propio, no amplía la V1.

Servicio EDIABAS C++ reducido, API IPC de diagnóstico, dibujo de relojes y carga de
descripciones UI arbitrarias requieren sus propios diseños. No amplían la V1 por
el hecho de aparecer en el objetivo de producto a largo plazo.

## Extensión SDK3 para apps en repositorios independientes (2026-12-03)

- [x] Proveedor público `gfx.h` sin dependencia LVGL, empaquetado en HDD/USB,
  propiedad/exclusión/recuperación; tests de facade y build SH4.
- [x] Normalización de teclado Map y foco explícito0/1, resolución opcional de
  símbolos; capacidades por perfil y min_framework3, sin cambiar módulo ABI mayor.
- [x] Petición de salida desde worker mediante cola privada y post periódico;
  datos persistentes por id fuera de directorios versionados.
- [x] Tests host de extracción/validez, cola concurrente, ABI aditiva y facade.
- [x] Autoarranque después de negociar capacidades; `init` con SDK definitivo,
  publicaciones posteriores sin repetir arranque (regresión host 2026-12-04).
- [ ] QNX emulado: cargar proveedor público, teclas y pérdida/recuperación de foco.
- [ ] Coche: secuencia física y polaridad, MENU/PDC, renderer muerto y recuperación.

Las apps (N57 Monitor y posteriores) no forman parte del repo CFW. Este bloque
publica las capacidades genéricas; no incorpora diagnosis ni parámetros de motor.

## Logging compartido (CFW 0.8.4)

- [x] Archivo del framework y un archivo por plugin en el HDD.
- [x] API para mensajes de módulos y captura de stdout/stderr de sus hijos.
- [x] Exportación USB genérica con modo de solo copia.
- [ ] Validar el registro y la exportación en vehículo.

- [x] 0.8.5 Página BMW compartida con modelos de texto, lista, radio y acciones.
- [ ] Validar en CIC el XML, foco, iconos y retorno de la demo.

- [x] IDEmu. Dos aplicaciones BMW independientes, XML externo en RAM, mismos IDs y acciones aisladas.
- [ ] Alta desde runtime tras el arranque, baja y reapertura sin reiniciar HmiMain.

- [x] Generador de variantes del reproductor multimedia para IDEmu.
- [ ] Validar el reproductor con audio y HDD reales.

- [x] Inventariar ResDB.bitmap, cruzar los usos XML y documentar las reglas de componentes nativos. Ver [catálogo](../../recursos-cic.md) y [componentes](../../componentes-cic.md).

- [x] Generar [rutas BMW](../../rutas-hmi.md) con Apps, gestor de instalaciones en Settings y accesos por ID compartiendo runtime. Comprobar navegación y comandos en host.
- [x] Sustituir Apps en el laboratorio por entradas directas native y exec. Mantener el autoarranque mediante CFS y acceso alternativo en gestión.
- [ ] Validar acceso desde los destinos Settings y VehicleInformation habilitados y operaciones de escritura con HDD de prueba.
