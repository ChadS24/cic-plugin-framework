# CIC Plugin Framework (CFW)

Framework autónomo de aplicaciones para BMW CIC HIGH, QNX 6.3.x / SH4 little-endian.

Una instalación pequeña y estable en flash (`CFW`) conecta el HMI original con un
runtime actualizable desde el HDD. Las aplicaciones y servicios residen en HDD.
No requiere teléfono, PC ni servidor externo durante su funcionamiento.

## Menús de la rama feature/native-hmi

[Guía de la variante sin Apps](docs/rutas-hmi.md) · [Pruebas y límites](docs/validation.md) · [Historial](docs/historial.md)

Cada plugin tiene una entrada en su sección BMW. El perfil de destino sitúa la gestión en Ajustes. En IDEmu se verificaron las dos clases de plugin con el perfil de control en Multimedia. Para reproducirlo, usa `tools/build_routes_lab.py`. El paquete USB normal de 0.8.5 conserva Apps. Los ZIP de laboratorio se preparan por separado y requieren una imagen limpia.

## Guía de CFW 0.8.5

[Laboratorio de XML independientes en IDEmu](docs/hmi-lab.md). Dos instancias BMW verificadas al arranque. Alta en caliente pendiente.

[Historial de versiones, migración y pruebas por subsistema](docs/historial.md)

- [Arquitectura, recorrido de una acción, API, ejemplo y compatibilidad](docs/hmi-native.md)
- [Evidencia SH4 y plan para XML independiente por plugin](docs/abi/hmi-plugin-resources.md)
- [Compilación, instalación, prueba, logs y recuperación](docs/hmi-validation.md)

## Estado (2026-12-13)

| Parte | Estado |
|---|---|
| [Distribución de menús](docs/rutas-hmi.md) | Laboratorio SH4 sin Apps. Entradas native y exec en su sección BMW, gestión en Settings y Multimedia por defecto |
| [Iconos](docs/recursos-cic.md) y [componentes BMW](docs/componentes-cic.md) | Galería local, 2.821 IDs y 45 reglas de generación |
| [Reproductor de laboratorio](docs/player-lab.md) | Build separado para IDEmu. Controles BMW y pistas simuladas |
| Laboratorio HLA y HLB | Carga y acciones independientes en IDEmu con XML externo en RAM. Solo build separado |
| Diseño, contratos, plan | escritos; ver "Lectura" |
| Contrato bootstrap -> runtime (`include/cicfw/runtime.h`) | implementado, no congelado |
| Loader portable (`src/bootstrap/loader.c`) | tests host y reintento/carga nativa en QNX emulado OK; coche pendiente |
| Bootstrap `CFW.so` + `CFW.xml` + `CFW.manifest` | checks ELF/XML OK; pantalla Apps solo con lista + etiqueta; runtime cargado al entrar en Apps (foco) en emulador |
| Trampolines de IDs reservados (acciones 110-117, datos 230-243) | compila; sin prueba de coche |
| Runtime `runtime.so` (CFW 0.8.5, ABI de framework 4) | menú Apps / Gestionar / Opciones; SDK4 centraliza el log del framework y de cada plugin |
| Plugins desde USB (`plugin.ini`, `pkg.sh`) | instalar, repintado al acabar y abrir demo LVGL en emulador; borrado robusto y `« Volver` solo host; ver [plugins](docs/plugins.md) |
| [Página BMW compartida](docs/plugins.md#hmi-bmw-085) | 0.8.5 experimental, API y demo SH4, simulación host, pendiente de CIC |
| Módulos native (`include/cicfw/module.h`) | contrato V1, `examples/native-demo`, fila "Reiniciar CIC", autoarranque al encender (`autostart=1`, carga en segundo plano del bootstrap); solo tests host y build |
| gfx LVGL por layermanager | render, alternancia de buffers y salida probados en QNX emulado; empaquetado como plugin `lvgl-demo`; coche pendiente |
| Kit para agentes y componentes UI | `out/CFW-sdk.zip`, CLI, plantilla gráfica y guías `.md`; seis componentes compartidos en `libcicfw-ui.so.1`; ver [SDK para agentes](docs/sdk/agent-sdk.md); vehículo pendiente |
| LVGL compartido 8.3.11 | `libcicfw-lvgl8.so.1` en HDD; SDK exportable `out/sdk`, contrato y hashes; host/SH4, vehículo pendiente |
| SDK gráfico público `include/cicfw/gfx.h` | `libcicfw-gfx.so` sin LVGL, exclusivo por proceso, propiedad/recuperación del overlay; 0.8.3: `present_rect` aditivo y staging único por VFB; tests host y build SH4; emulador/coche pendientes |
| Instalador USB (`copie_scr.sh`, como el de AA) | exportación genérica a `CFWLOGS/`; `CFW/logs_only` exporta sin instalar ni reiniciar; coche **pendiente** |
| Prueba en coche | **pendiente** |
| Android Auto como módulo native | pendiente (no se toca `cic-aa-plugin`) |

**La página nativa de 0.8.5 sigue pendiente de prueba en vehículo.** Un build o un test host no demuestran
compatibilidad (ver [validación](docs/validation.md)).

Recibo anterior (CFW 0.5): flash **8753 / 16384 B** (CFW.so stripped 6164 B,
CFW.xml 2085 B, CFW.manifest 504 B); `runtime.so` 23264 B en HDD; `native_demo.so`
2804 B en el USB de ejemplo.

CFW 0.8: consultar `out/receipt.txt` para tamaños y hashes actuales (SDK3 cambia
el bootstrap). Una app de otro repositorio consume los headers públicos y
`/mnt/hbdebug/cicfw/libcicfw-gfx.so`; no copia `src/gfx` ni necesita enlazar BMW.
El autoarranque espera a la primera negociación de capacidades del bootstrap;
los módulos reciben las capacidades definitivas durante `init` (regresión host).
Ver [SDK3 gráfico/entrada](docs/sdk/gfx-input.md). N57 Monitor vive en su repositorio,
no forma parte del framework. Sin `addHandlerWithMap` el menú sigue disponible,
pero las capacidades de teclas/foco normalizados se publican a cero.

## Estructura

```text
include/cicfw/runtime.h        contrato C bootstrap -> runtime (público)
include/cicfw/module.h         contrato C runtime -> módulo native (público)
src/cic/cic_plugin_abi.h       declaraciones privadas BMW/CIC (solo bootstrap/adaptador)
src/bootstrap/loader.{h,c}     máquina de estados de carga, portable, testeable en host
src/bootstrap/bootstrap.cpp    plugin nativo: factory, foco de Apps, carga en segundo plano, trampolines, destroy
src/bootstrap/reserved.h       IDs reservados de CFW.xml (+ tabla id -> modelType)
src/runtime/runtime.c          runtime: menú, abrir apps, instalar/borrar, reinicio
src/runtime/{menu,catalog,plugin_ini}.c  lógica pura del menú, catálogo y plugin.ini
src/runtime/modules.c          carga y llamadas de módulos native
src/runtime/cic_hmi.c          adaptador HMI (dlsym de clases BMW)
packaging/hdd/pkg.sh           instalador/desinstalador (proceso aparte)
packaging/plugins/lvgl-demo/   plugin.ini de la demo LVGL
examples/native-demo/          módulo native de ejemplo
packaging/flash/CFW.*          XML y manifest instalados en flash
tests/host/                    tests C89 host (loader, plugins, módulos, gfx)
tools/build.py                 cross-build SH4, strip, checks y recibo
tools/check_elf.py             checks ELF sin toolchain
tools/run_host_tests.py        compila y ejecuta tests host
packaging/installer/           instalador USB (copie_scr.plain.sh, se codifica al empaquetar)
src/tools/cfwtool.c            ayudante del instalador: verify y sysreboot
tools/encdec_sh.py             codificador de copie_scr.sh (copia del de cic-aa-plugin)
src/gfx/                      LVGL, framebuffer y adaptador privado GF/lmgr
tools/build_gfx.py             demo autónoma HDD; --host-test para render en memoria
docs/                          diseño, ABI, contratos, despliegue, validación, plan
```

## Uso

Tests host con GCC. Preparar las bibliotecas de UI antes de la suite completa.

```powershell
python tools/build_ui.py --host
python tools/run_host_tests.py
```

Cross-build (QNX 6.3 SH toolchain `ntosh-*-3.3.5`; `QNX_HOST`/`QNX_TARGET`,
por defecto `C:/QNX630/...`, igual que cic-aa-plugin):

```powershell
python tools/build.py
```

Salida en `out/` (ignorado por git): `out/pkg/flash/CFW/`, `out/pkg/hdd/cicfw/`,
`out/pkg/usb/` (USB de instalación: `copie_scr.sh`, `CFW/`, `plugins/`; también
`out/CFW-<versión>-usb.zip` para extraer en la raíz de un FAT32) y
`out/receipt.txt` con tamaños, SHA256 y resultado de checks. El build falla si:
el ELF no es SH4/ELF32/LE/ET_DYN; `pluginAppInfo` no mide 20 B o +12/+16 no
apuntan a create/destroy; hay dependencias fuera de libc y las bibliotecas BMW
enlazadas por stubs; `addDataUpdateHandler` se importa directo; hay constructores
estáticos; los IDs de `CFW.xml` no coinciden con `reserved.h`; o flash > 16384 B.
Los stubs de enlace nunca se empaquetan. **build.py no despliega nada al coche.**

Demo gráfica independiente (LVGL 8.3.11 fijado por commit/SHA256, licencia MIT):

```powershell
python tools/build_gfx.py --host-test
python tools/build_gfx.py
```

Genera `out/cicfw-gfx-demo.zip`: ejecutable HDD, launcher manual con recuperación,
licencia y recibo. `build.py` lo empaqueta además como plugin `lvgl-demo` del USB.
Ver [uso, ABI gráfica y pendientes reales](docs/gfx-lvgl.md).

## Lectura

- [Diseño y decisiones](docs/superpowers/specs/2026-12-02-cic-framework-design.md)
- [ABI CIC y procedencia](docs/abi/cic-sh4.md)
- [Comparación con el plugin funcional](docs/plugin-comparison.md)
- [Contratos del framework](docs/sdk/contracts.md)
- [Despliegue y recuperación](docs/deployment.md)
- [Validación y límites](docs/validation.md)
- [Referencias y límites de reutilización](docs/references.md)
- [Orden de implementación](docs/superpowers/plans/2026-12-02-cic-framework.md)
- [Port LVGL autónomo](docs/gfx-lvgl.md)
- [Reglas para agentes](AGENTS.md)

## Decisiones principales

- Nombre `CFW` (3 letras, como `AAP`/`CMD`, únicos nombres probados en coche).
- El XML (`DescFile`) se lee al arrancar HmiMain, antes de garantizar HDD: vive en
  flash como XML **genérico reservado**, nunca uno por app.
- El bootstrap registra en la factory todos los handlers (trampolines); el runtime
  nunca llama a `addHandler`.
- `exec` se ejecuta en un proceso aparte. `native` comparte HmiMain y requiere
  confianza. Los dos niveles de acceso nativo del diseño inicial quedaron
  como propuesta. Ver [contratos](docs/sdk/contracts.md).
- Gráficos propios: proceso aparte con LVGL sobre el layermanager (ruta ya probada en
  coche por el splash del instalador AA).
- Android Auto (`cic-aa-plugin`) no se modifica en este trabajo; su port será un
  módulo native con el mismo menú (filas del módulo + terminalUI 20 reservado).
- Plugins (decisión del usuario): `plugin.ini` mínimo; instalar, actualizar si la
  versión es distinta y borrar desde el menú; la etiqueta solo muestra errores.

El SDK público es una API C versionada; las implementaciones pueden escribirse en
C++ compatible con el compilador SH4 (sin STL, excepciones ni RTTI en la frontera).
EDIABAS será un servicio opcional independiente. La distribución, licencias y
atribuciones se fijarán antes de incorporar código de otros proyectos (p. ej. LVGL).

## LVGL para plugins

CFW compila y suministra LVGL: los plugins compilan solo su interfaz contra
el SDK exportado, sin descargar ni compilar el motor. Ver
[contrato LVGL compartido](docs/sdk/lvgl.md).
`python tools/build_lvgl.py --host` genera la biblioteca host; `python tools/build.py`
genera SH4, SDK y el USB CFW 0.8. SDK reutilizable: `out/CFW-lvgl-sdk.zip`.
La demo/splash autónoma conserva LVGL integrado para arrancar antes de instalar CFW.

## Crear plugins con un agente

Extraer `out/CFW-sdk.zip` y entregar su `AGENTS.md` al agente. El kit contiene
`cfw.py new/check/build/preview/package`, una plantilla funcional y guías de
componentes, foco/iDrive, pruebas y recuperación. El plugin compila solo su código;
CFW proporciona UI/LVGL. Ver [mantenimiento y validación del kit](docs/sdk/agent-sdk.md).
