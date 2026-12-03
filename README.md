# CIC Plugin Framework (CFW)

Framework autónomo de aplicaciones para BMW CIC HIGH, QNX 6.3.x / SH4 little-endian.

Una instalación pequeña y estable en flash (`CFW`) conecta el HMI original con un
runtime actualizable desde el HDD. Las aplicaciones y servicios residen en HDD.
No requiere teléfono, PC ni servidor externo durante su funcionamiento.

## Estado (2026-12-03)

| Parte | Estado |
|---|---|
| Diseño, contratos, plan | escritos; ver "Lectura" |
| Contrato bootstrap -> runtime (`include/cicfw/runtime.h`) | implementado, no congelado |
| Loader portable (`src/bootstrap/loader.c`) | tests host y reintento/carga nativa en QNX emulado OK; coche pendiente |
| Bootstrap `CFW.so` + `CFW.xml` + `CFW.manifest` | checks ELF/XML OK; Apps visible, botones nativos y carga del runtime al entrar en Apps (foco) probados en emulador |
| Trampolines de IDs reservados (acciones 110-117, datos 230-243) | compila; sin prueba de coche |
| Runtime de prueba `runtime.so` (log en HDD) | attach/open, acción 110 y reapertura probados en emulador con rutas respaldadas en RAM; HDD real pendiente |
| Instalador USB, prueba en coche Tarea 1 | **pendiente** |
| Lista nativa (`raListModel` 103, acción 111) | rellenado desde runtime y selección de fila probados en emulador; coche pendiente |
| Catálogo, SDK de módulos (Tareas 2-4) | diseño |
| gfx LVGL por layermanager | render, alternancia de buffers y salida probados en QNX emulado; tests host y build SH4 OK; coche pendiente |

**Nada se ha probado en vehículo.** Un build o un test host no demuestran
compatibilidad (ver [validación](docs/validation.md)).

Último recibo de build: flash **7379 / 16384 B** (CFW.so stripped 5168 B,
CFW.xml 1707 B, CFW.manifest 504 B); runtime de prueba 2820 B en HDD.

## Estructura

```text
include/cicfw/runtime.h        contrato C bootstrap -> runtime (público)
src/cic/cic_plugin_abi.h       declaraciones privadas BMW/CIC (solo bootstrap/adaptador)
src/bootstrap/loader.{h,c}     máquina de estados de carga, portable, testeable en host
src/bootstrap/bootstrap.cpp    plugin nativo: factory, Abrir, trampolines, destroy
src/bootstrap/reserved.h       IDs reservados de CFW.xml (+ tabla id -> modelType)
src/runtime/probe.c            runtime de prueba: registra attach/open/dispatch/shutdown
packaging/flash/CFW.*          XML y manifest instalados en flash
tests/host/                    tests C89 del loader (gcc nativo)
tools/build.py                 cross-build SH4, strip, checks y recibo
tools/check_elf.py             checks ELF sin toolchain
tools/run_host_tests.py        compila y ejecuta tests host
src/gfx/                      LVGL, framebuffer y adaptador privado GF/lmgr
tools/build_gfx.py             demo autónoma HDD; --host-test para render en memoria
docs/                          diseño, ABI, contratos, despliegue, validación, plan
```

## Uso

Tests host (cualquier gcc; C89 estricto con `-Werror`):

```powershell
python tools/run_host_tests.py
```

Cross-build (QNX 6.3 SH toolchain `ntosh-*-3.3.5`; `QNX_HOST`/`QNX_TARGET`,
por defecto `C:/QNX630/...`, igual que cic-aa-plugin):

```powershell
python tools/build.py
```

Salida en `out/` (ignorado por git): `out/pkg/flash/CFW/`, `out/pkg/hdd/cicfw/` y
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
licencia y recibo. No se instala automáticamente ni se integra aún con iDrive/CFW.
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
- Módulos en dos niveles: **SDK** (solo API C, portable) y **nativo** de confianza
  (`CICFW_CAP_NATIVE` + perfil HmiMain exacto). Ninguno está aislado: corren dentro
  de HmiMain. V1 implementa solo el nivel SDK.
- Gráficos propios: proceso aparte con LVGL sobre el layermanager (ruta ya probada en
  coche por el splash del instalador AA).
- Android Auto (`cic-aa-plugin`) no se modifica en este trabajo; un port futuro sería
  un módulo nativo tras las puertas de Tareas 1 y 2.

El SDK público es una API C versionada; las implementaciones pueden escribirse en
C++ compatible con el compilador SH4 (sin STL, excepciones ni RTTI en la frontera).
EDIABAS será un servicio opcional independiente. La distribución, licencias y
atribuciones se fijarán antes de incorporar código de otros proyectos (p. ej. LVGL).
