# Encargo de plugin para un agente

Copia esta plantilla al encargo del proyecto y completa los campos antes de
implementar. Usa [AGENTS.md](../AGENTS.md) como contrato de trabajo.

## Objetivo

- ID y nombre del plugin: …
- Necesidad del usuario y comportamiento observable: …
- Pantallas, menú, pestañas y acciones concretas: …
- Resoluciones: 800×480 y 1280×480.
- Textos/idioma y unidades: …
- Fuera de alcance solicitado: …

## Datos y permisos

- Fuente local/demo inicial: …
- Campos, unidades, frecuencia y límites: …
- Validez/caducidad y representación de datos ausentes: …
- Acceso externo o diagnóstico autorizado explícitamente, si existe: …
- Timeout, cancelación y parada del trabajo de datos: …
- Qué información privada debe excluirse de logs y entrega: …

## Entorno fijado

- Ruta al SDK extraído (`CFW_SDK_DIR` para identificarla): …
- SHA256 de `sdk.json`, fijado en `sdk.lock.json`: …
- Ruta al proyecto nuevo: …
- Plataforma host/GCC: …
- QNX 6.3 SH4, `QNX_HOST` y `QNX_TARGET`: …

## Instrucciones al agente

Lee las guías en el orden de `AGENTS.md`. Genera el proyecto con el SDK fijado.
Edita `app.c`, `app.h` y metadatos; conserva el adaptador, renderer, transporte y
recuperador de la plantilla. Usa componentes de la biblioteca compartida, sin
copiar LVGL ni código privado. No bloquees HmiMain/UI; aplica datos en el hilo del
renderer. BACK y visibilidad conservan la navegación común. No despliegues.

## Criterios verificables

- [ ] Cada pantalla/acción del objetivo tiene un caso comprobable.
- [ ] Preview legible a ambas resoluciones.
- [ ] Giro, PUSH, pestañas, modal, BACK, releases, cero pasos y extremos comprobados.
- [ ] Datos ausentes/caducados visibles como inválidos.
- [ ] Integridad y lock verificados; build SH4 y paquete correctos.
- [ ] Si cambia infraestructura: foco y muerte/recuperación de procesos ensayados.
- [ ] Entrega sin firmware, PRG, credenciales ni claves.
- [ ] Informe distingue host, SH4 y pruebas de ejecución realmente realizadas.

## Comandos de entrega

Sustituye `SDK` y `PROJECT` por las rutas acordadas, entrecomilladas si contienen
espacios. Conserva salidas y errores; no declares éxito de comandos no ejecutados.

```text
python SDK/cfw.py new --id demo --name Demo --output PROJECT
python SDK/cfw.py check --project PROJECT --target host
python SDK/cfw.py build --project PROJECT --target sh4
python SDK/cfw.py preview --project PROJECT
python SDK/cfw.py package --project PROJECT
```

Adapta ID y nombre al objetivo solo en `new`. Para iterar sobre el mismo proyecto,
repite check/build/preview/package; no vuelvas a generar encima de su directorio.
Entrega fuentes, ZIP, recibo, capturas, comandos/resultados y pendientes concretos.
