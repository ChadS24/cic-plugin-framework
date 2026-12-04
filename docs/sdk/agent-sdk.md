# Kit CFW 0.8 para agentes

CFW distribuye `out/CFW-sdk.zip`: cabeceras públicas, bibliotecas compiladas,
herramientas Python y documentación Markdown. El agente empieza por `AGENTS.md`
dentro del ZIP extraído, genera una app y trabaja en `app.c` / `app.h`.
La plantilla suministra la coordinación native/renderer/recuperación.

Los seis componentes comunes viven en `libcicfw-ui.so.1`, sobre el LVGL compartido:
marco con título/estado, menú, pestañas, confirmación, tarjeta e indicador.
Firmas: [ui.h](../../include/cicfw/ui.h). Contenido y callbacks pertenecen al plugin.

## Construir y comprobar el SDK

Desde la raíz del framework:

```text
python tools/build_ui.py --host
python tools/build.py
python tools/run_host_tests.py
python tools/validate_agent_sdk.py --sdk-zip out/CFW-sdk.zip --output ../agent-sdk-validation
```

La salida de validación debe ser nueva: el comprobador no sobrescribe directorios.
GCC host y Python 3.10+ para pruebas/previews; toolchain QNX 6.3 SH4 para el paquete
del framework y de las apps. `QNX_HOST`/`QNX_TARGET` identifican la instalación QNX;
no se redistribuye el compilador.

`build_ui.py --host` genera bibliotecas Windows o Linux según la máquina host.
Ejecutarlo también en Linux para entregar esa plataforma. El build SH4 conserva
las plataformas ya compiladas solo si sus entradas siguen siendo coherentes.
Después de añadir una plataforma o actualizar documentos, ejecutar
`python tools/export_sdk.py` para regenerar el kit completo y sus hashes.

## Contratos y alcance de verificación

- `sdk.json`: inventario completo del kit; `sdk.lock.json` de la app fija su hash.
- `lvgl-sdk.json`: inventario gráfico. `ui-sdk.json`: entradas del proveedor UI.
- ABI del módulo V1 y contrato LVGL existentes conservados. UI tiene contrato propio
  y SONAME `libcicfw-ui.so.1`; solo se carga en procesos renderer.
- `new/check/build/preview/package` no despliegan a USB, flash ni vehículo.
- Preview y tests de componentes: LVGL y UI reales en host; gráficos del CIC
  simulados en las pruebas de procesos. Build SH4: arquitectura/imports/rutas
  verificados. Cargador QNX, mando físico y coche requieren evidencia aparte.

La instalación de CFW y del plugin continúa separada. N57 no se migra a estos
componentes ni cambia su navegación en esta tarea.
