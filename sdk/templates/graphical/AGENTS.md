# Trabajar en este plugin CFW

Este proyecto usa un SDK público externo. Localiza la carpeta que contiene
`cfw.py`, `sdk.json` y `AGENTS.md`; `CFW_SDK_DIR` puede identificar esa ruta en tu
entorno. No presupongas una ruta personal ni un checkout de CFW. La CLI obtiene
su raíz desde el propio script. El `sdk.lock.json` de este proyecto fija el SDK.

Lee en ese SDK, en orden: `AGENTS.md`, `docs/quickstart.md`, `docs/components.md`,
`docs/lifecycle.md`, `docs/build-preview.md` y `docs/packaging-recovery.md`.
Las firmas están en `include/cicfw/ui.h` y `include/cicfw/module.h`. No necesitas
fuentes privadas, firmware, PRG ni las fuentes LVGL para desarrollar aquí.

## Archivos propios de la aplicación

- `app.c`: pantallas, datos, callbacks y acciones específicas.
- `app.h`: declaraciones de la aplicación, manteniendo las firmas de callbacks.
- `plugin.ini`: identidad y metadatos del plugin según su esquema.

`adapter.c`, `renderer.c`, `transport.h` y `recovery.c` son el adaptador native,
renderer, transporte y recuperador, respectivamente. Ese código es
infraestructura suministrada por el SDK. Conserva su comportamiento; no la copies
a `app.c` ni cambies foco/salida para resolver una necesidad de contenido.
Modificarla requiere alcance explícito y pruebas de ciclo de vida.

## Contrato que debes conservar

`app_init` recibe el contexto UI del renderer. `app_key` devuelve 1 para consumir
una tecla específica y 0 para navegación común; BACK siempre alcanza esa
navegación. `app_action` atiende sus acciones. `app_tick` aplica datos sin bloquear.
`app_shutdown` detiene trabajo y libera recursos propios antes de destruir la UI.

UI/LVGL solo en el renderer y su hilo. Datos/E/S/diagnóstico bloqueante fuera de
HmiMain y de UI; entrega copias acotadas y validez explícita. No guardes punteros
prestados de callbacks ni compartas objetos LVGL entre procesos/hilos. No descargues
bibliotecas con referencias activas. La visibilidad la gestiona el adaptador;
no inventes eventos MENU ni evites la recuperación del overlay.

No redefinas structs públicos, uses objetos BMW por ABI, copies backends privados
ni recompiles LVGL. Acceso diagnóstico requiere permiso y alcance explícitos;
datos demo/locales son el punto de partida. No incluyas credenciales, claves,
firmware o datos privados en el paquete. No despliegues a USB, flash o vehículo.

## Comprobar y entregar

En estos comandos `SDK` es la carpeta externa del SDK fijado y `PROJECT` este
proyecto. Usa rutas entrecomilladas si contienen espacios.

```text
python SDK/cfw.py check --project PROJECT --target host
python SDK/cfw.py build --project PROJECT --target sh4
python SDK/cfw.py preview --project PROJECT
python SDK/cfw.py package --project PROJECT
```

Para generar otro proyecto en una carpeta nueva:

```text
python SDK/cfw.py new --id demo --name Demo --output PROJECT
```

No sobrescribas este proyecto ni alteres `sdk.lock.json` para ocultar una
incompatibilidad. Conserva el SDK completo: `sdk.json` cubre su inventario y
`lvgl-sdk.json` el inventario gráfico.

Verifica preview a 800×480 y 1280×480, lista vacía/extremos, releases/cero pasos,
modal y orden BACK. Si cambias infraestructura prueba además foco y muerte de
procesos con recuperación sin UI/LVGL. Entrega ZIP/recibo, capturas y resultados;
separa pruebas host, build SH4 y ejecución real. Un build no acredita coche.
