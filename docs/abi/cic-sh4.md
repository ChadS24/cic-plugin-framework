# ABI CIC SH4: referencia inicial

## Fuente primaria local

Repositorio hermano `../cic-aa-plugin`, HEAD observado
`3beb36b662a29a30fc43fc75e68edef694ede9a4`, rama `feature/c13-e90`.
El árbol tenía cambios locales; HEAD no identifica por sí solo todos los bytes leídos.
No se ha modificado ese árbol.

`src/plugin/AAPlugin.cpp` SHA256:
`9c39ef2026c132b41c8c28156e2f7e8978a47387e057dc04456ba776cfbaaa5a`.

`src/plugin/AAPlugin.manifest` SHA256:
`36dd545c4f91de527627649b39561b39e246fc537637608088d004629f90601e`.

Referencias complementarias: `../04_analysis/PLUGIN_SYSTEM_RECONSTRUCTION.md`,
`../04_analysis/LIBAPPFRAMEWORK_ANALISIS.md` y `../cic-aa-plugin/tools/build.py`.
Los documentos de análisis describen evidencia estática; no reemplazan un recibo de coche.

## Layout utilizado por el plugin existente

| Offset | Campo | Tratamiento |
|---|---|---|
| 0..11 | tres palabras opacas | conservar ceros; no inventar nombres/versiones |
| 12 | create | puntero función de factory |
| 16 | destroy | puntero función de destrucción |

La estructura exportada por el plugin actual ocupa 20 bytes; el análisis del
cargador demuestra consumo de esos campos, no el tamaño universal del SDK BMW.
Punteros y unsigned int de 32 bits; SH4 little-endian.

```cpp
void* create(bmw::IDispatcher&, const char* name,
             const bmw::Bundle& dependencies, const bmw::Bundle& parameters);
void destroy(void* native_app);
```

El constructor nativo de PluginApp recibe BasicString<char> por valor. La declaración
local de BasicString contiene un puntero. Delegate utilizado: objeto + stub, 8 bytes.
El plugin reserva 128 palabras para PluginApp: es un almacenamiento sobredimensionado,
**no prueba del tamaño real de la clase**. No copiar una vtable NBT de 34 slots.
La destrucción existente invoca el deleting destructor nativo en vtable[1]; no usar
delete de una declaración incompleta ni un allocator C++ diferente.

`addHandlerWithMap` falta en el framework C13/2010; mantener detección de capacidades
y la ruta de handlers Parcel. No imponer esa exportación como dependencia del loader.
updateModel no debe ejecutarse desde create antes de que el adaptador esté iniciado.

## Herramientas

Base existente: `ntosh-g++-3.3.5`, `-m4 -ml -fPIC -Os -fno-exceptions -fno-rtti`.
No requerir C++11/17, std::filesystem, std::thread ni runtime .NET. Verificar los flags
de enlace y SONAME contra build.py antes de crear el build propio.
Los stubs de enlace nunca deben incluirse en el paquete del vehículo.

## Compatibilidad

Primera referencia: HmiMain 9283417A según cabecera del plugin. C13 y otras variantes
son perfiles a comprobar, no compatibilidad heredada automáticamente de Android Auto.
Las llamadas por dirección requerirán perfil exacto y firmas verificadas. V1 debe
preferir exportaciones ya utilizadas y no necesita hooks de vídeo/teclas específicos AA.

## Hallazgos del contraste directo con el build

build_plugin usa además -fcheck-new y enlaza con ntosh-ld -EL -shared -z defs,
libc.so.2 y pic/libgcc.a. Ese método evita introducir libstdc++ de otro entorno.
El build actual NO ejecuta ntosh-strip sobre AAPlugin.so (sí en otras bibliotecas).
Los 82658 bytes del paquete local no son una medida stripped demostrada; el objetivo
16 KiB del nuevo bootstrap requiere un build y recibo propio.

onConnect carga libcicaa desde HDD con dlopen(..., 2), resuelve símbolos C y mantiene
la biblioteca cargada. Este patrón funcional es la referencia de apertura diferida.

UiGuard del plugin serializa ciertas actualizaciones desde workers con un mutex;
no las traslada al hilo HMI. Las llamadas nativas de vídeo usan otro ejecutor ProcUnit
con comprobaciones. La política UI-only del framework es una decisión nueva: no
atribuir al plugin existente un único dispatcher universal ni copiar post/Runnable
ARM. Validar un dispatcher CIC antes de aplicar resultados asíncronos de listas.
