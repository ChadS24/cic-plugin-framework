# Historia y compatibilidad de CFW

La versión procede de `CF_VERSION_TEXT` en [runtime.c](../src/runtime/runtime.c). La ABI mínima de `plugin.ini` usa `CF_FRAMEWORK_ABI`. Son independientes de las ABI mayores del [runtime](../include/cicfw/runtime.h) y del [módulo](../include/cicfw/module.h), ambas V1 en 0.8.5. Los commits identifican cambios de código y no acreditan publicaciones, instalación ni pruebas en un vehículo.

## Evolución experimental de los menús BMW

Estos cambios de `feature/native-hmi` no modifican la versión del paquete USB ni la ABI pública. El orden permite distinguir los resultados de imágenes de prueba diferentes.

| Commit | Alcance |
|---|---|
| [83259b0](https://github.com/josemalm32/cic-plugin-framework/commit/83259b0) | [Reproductor Sonora](player-lab.md) con datos simulados y controles BMW |
| [653bf5a](https://github.com/josemalm32/cic-plugin-framework/commit/653bf5a) | [Índice de imágenes](recursos-cic.md) y [reglas de componentes](componentes-cic.md) |
| [fdabed6](https://github.com/josemalm32/cic-plugin-framework/commit/fdabed6) | Primer gestor CFS con Apps y runtime compartido |
| [72da0a4](https://github.com/josemalm32/cic-plugin-framework/commit/72da0a4) | [Entradas directas](rutas-hmi.md), traslado del arranque a CFS y ejemplo exec |

## Cronología verificada

| Versión | ABI de framework | Commit | Qué cambió |
|---|---:|---|---|
| Prototipo | — | `d901dba`, `22a6cd0`, `e2d8de3` | Loader portable, bootstrap SH4, runtime de prueba y cambio de nombre de CF a CFW |
| Integración inicial | — | `0ede5de`, `2e9b81a`, `67fb116`, `cad9c46` | Eventos reservados, peticiones de datos, ensayo de LVGL y menú en IDEmu, carga por foco y lista nativa |
| 0.2 | 1 | `9e0e09a`, `2564010`, `1ee9457` | Catálogo, instalación USB, actualización, retirada de la versión activa y etiqueta de errores |
| 0.3 | 2 | `e04366a`, `293e250` | Módulos native, demo y oferta de reinicio tras instalar o actualizar |
| 0.4 | 2 | `243683a`, `4f68c95` | Carga diferida con autoarranque y primer instalador USB del framework |
| 0.5 | 2 | `eed1947` | Splash con progreso y comprobación de versiones de plugins instalados |
| 0.6 | 3 | `a5725cb` | Interfaz gráfica pública, entrada normalizada, visibilidad y ciclo de vida |
| 0.7 | 3 | `cd491f7`, `c3c3f55` | LVGL compartido, SDK exportable y evidencias de validación |
| 0.8 | 3 | `417f9d8`, `0f0853e` | SDK para agentes, UI compartida y corrección de la comprobación de espacio con la shell del instalador |
| 0.8.3 | 3 | `5121f6f` | Presentación de rectángulos y reutilización del búfer de preparación por VFB |
| 0.8.4 | 4 | `00ee040` | Registro centralizado del framework, plugins y procesos hijos |
| 0.8.5 | 4 | `1512d58`, `36d3f91` | Página BMW compartida, demo y análisis de recursos locales y remotos |

No aparecen valores intermedios 0.8.1 o 0.8.2 en el historial consultado de la constante. Para reproducir la comparación desde la raíz usar `git log --reverse -p -G "CF_VERSION_TEXT|CF_FRAMEWORK_ABI " -- src/runtime/runtime.c` y `git show <commit>`.

## Migrar un plugin

1. **Identificar dependencias.** Una app ejecutable usa su proceso. Un módulo native depende de ABI de framework 2 o superior y se carga en HmiMain. Ver [formato y ciclo de vida](plugins.md). Actualizar la versión de la app cuando cambie el contenido. El menú detecta diferencias de versión sin ordenar semánticamente los números.
2. **Comprobar extensiones.** Una aplicación que requiere la API gráfica de 0.6 declara al menos 3. Para funciones de registro de procesos de 0.8.4 requiere 4. Comprobar siempre tamaño y función opcional. Para 0.8.5 verificar además `CICFW_HOST_CAP_HMI_PAGE`. Si se permite una versión anterior, ofrecer un camino de uso sin esa extensión.
3. **Mantener los contratos gráficos.** Consultar [entrada y gráficos](sdk/gfx-input.md), [LVGL](sdk/lvgl.md) y [SDK de agentes](sdk/agent-sdk.md). Validar el SDK fijado por el proyecto. El entero de ABI del plugin no certifica por sí solo la versión de los componentes gráficos.
4. **Preservar datos.** El instalador de plugins activa la nueva carpeta y limpia versiones anteriores. Usar `data_dir` para almacenamiento persistente. El directorio de instalación no es un almacén persistente. Antes de volver a una versión anterior comprobar también la compatibilidad del formato de datos.
5. **Comprobar el resultado.** Conservar el recibo del paquete, la versión activa y el registro de arranque. Un cambio de `active` no descarga una biblioteca mapeada. Ver [operación y recuperación](deployment.md) y [prueba de 0.8.5](hmi-validation.md).

## Evidencias y límites

| Subsistema | Dónde contrastarlo | Qué sigue abierto |
|---|---|---|
| Carga y ABI SH4 | [Análisis de ABI](abi/cic-sh4.md), [loader](../tests/host/test_loader.c) | El emulador con archivos en RAM no reproduce el montaje real del HDD |
| Catálogo y callbacks | [Plugins](../tests/host/test_plugins.c), [módulos](../tests/host/test_modules.c) | El host no ejecuta la integración BMW real |
| Instalador y recuperación | [Pruebas del script](../tests/host/test_installer.py), [matriz histórica](validation.md) | Rutas simuladas, comportamiento real de EFS y shell del CIC |
| Gráficos | [Pruebas históricas de LVGL](gfx-lvgl.md), [SDK gráfico](../tests/host/test_gfx_sdk.c) | La demo autónoma en IDEmu no valida todos los renderers ni su recuperación física |
| iDrive y foco | [Entrada](../tests/host/test_input.c), [mapas](../tests/host/test_input_map.c), [solicitudes](../tests/host/test_requests.c) | Orden de foco y teclas en el vehículo |
| Kit y UI | [Exportación](../tests/host/test_sdk_export.py), [ciclo de vida](../tests/host/test_agent_sdk_lifecycle.py), [UI](../tests/host/test_ui.c) | Un proyecto empaquetado puede seguir requiriendo prueba en QNX |
| Alta de una app por plugin | [Análisis del conector local](abi/hmi-plugin-resources.md) | [Dos instancias en IDEmu](hmi-lab.md). Pendientes HDD físico, alta y baja sin reinicio |

Los documentos de `docs/superpowers/` conservan propuestas y tareas de su época. Para determinar qué está implementado, contrastar las cabeceras públicas, el XML y el instalador de la revisión elegida. Los tamaños de flash, pruebas y resultados históricos solo corresponden a su build.
