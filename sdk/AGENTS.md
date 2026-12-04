# SDK CFW: entrada para agentes

Este directorio es el SDK público completo. Puedes desarrollar un plugin con sus
cabeceras, bibliotecas y herramientas sin acceder al repositorio de CFW, firmware,
fuentes privadas BMW ni fuentes del motor LVGL.

## Lee en este orden

1. [Inicio rápido](docs/quickstart.md): requisitos y primer proyecto.
2. [Componentes](docs/components.md): API y recetas compiladas de referencia.
3. [Ciclo de vida, entrada y foco](docs/lifecycle.md): límites que debes conservar.
4. [Build, pruebas y preview](docs/build-preview.md): evidencias necesarias.
5. [Paquete y recuperación de errores](docs/packaging-recovery.md): entrega verificable.
6. [Plantilla de encargo](docs/agent-task.md): concreta el trabajo antes de editar.

Las firmas vigentes están en [ui.h](include/cicfw/ui.h),
[module.h](include/cicfw/module.h), [lvgl.h](include/cicfw/lvgl.h) y
[gfx.h](include/cicfw/gfx.h). No redefinas sus estructuras ni inventes servicios.
La [plantilla gráfica](templates/graphical/app.c) muestra los componentes juntos.

## Recorrido mínimo

`SDK` es la carpeta extraída que contiene este archivo y `cfw.py`; `PROJECT` es
un directorio nuevo. Sustituye ambas rutas y entrecomíllalas si contienen espacios.
Ejecuta los comandos desde cualquier directorio:

```text
python SDK/cfw.py new --id demo --name Demo --output PROJECT
python SDK/cfw.py check --project PROJECT --target host
python SDK/cfw.py build --project PROJECT --target sh4
python SDK/cfw.py preview --project PROJECT
python SDK/cfw.py package --project PROJECT
```

## Qué editar y qué conservar

Edita `app.c`, `app.h` y `plugin.ini` del proyecto generado para su contenido,
comportamiento y metadatos. Lee antes su propio `AGENTS.md`. El adaptador native,
renderer, transporte y recuperador son infraestructura suministrada por el SDK:
conserva su coordinación de procesos, foco y salida. Un cambio a esa
infraestructura exige una tarea explícita y sus pruebas de ciclo de vida.

`sdk.json` inventaría y verifica todos los archivos distribuidos salvo él mismo;
`sdk.lock.json` en cada proyecto fija el SHA256 de ese manifiesto. Conserva el
SDK exacto usado para construir. `lvgl-sdk.json` describe además el inventario
de cabeceras/bibliotecas gráficas. No desactives la integridad para sortear errores.

## Límites obligatorios

- Usa la ABI C pública: sin STL, excepciones, objetos BMW ni propiedad de memoria
  C++ atravesando el contrato del módulo. No copies backends privados.
- UI y LVGL viven exclusivamente en el renderer y en su hilo de UI. El módulo
  alojado en HmiMain y el recuperador no dependen de UI/LVGL.
- No bloquees HmiMain ni el hilo UI con red, archivos, diagnóstico o esperas.
  Usa trabajo separado y entrega instantáneas de datos al renderer.
- BACK siempre llega a la navegación común. La visibilidad real gobierna el foco;
  no inventes una tecla MENU para sustituirla.
- No recompiles ni copies el motor LVGL al plugin; enlaza las bibliotecas del SDK.
  No descargues una biblioteca con callbacks, trabajos o instancias pendientes.
- Datos locales/demo por defecto. Un acceso diagnóstico necesita alcance y permiso
  explícitos; el SDK no concede permisos ni aporta PRG o firmware.
- No incluyas credenciales, claves, firmware ni datos privados en fuentes o ZIP.
  Compilar o empaquetar nunca autoriza desplegar a USB, flash o vehículo.

## Terminado significa

Entrega el código, preview de 800×480 y 1280×480, resultado de los casos de entrada,
build SH4 y paquete con recibo verificable. Distingue lo comprobado en host, lo
compilado para SH4 y cualquier prueba real autorizada y realizada. Host y SH4
no acreditan funcionamiento en el coche. Enumera las verificaciones pendientes.
