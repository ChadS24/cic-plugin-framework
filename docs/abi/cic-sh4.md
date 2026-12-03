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

## Uso en este repositorio (`src/cic/cic_plugin_abi.h`)

Solo se declaran: ctor de PluginApp, `addHandler(unsigned, Delegate)`,
`updateModel(unsigned, const char*)`, ctor/dtor de `BasicString<char>` y
`operator new` (`_Znwj`, libecpp-ne.so.4). Asserts de compilación: punteros 32 bits,
Delegate 8 B, `CicPluginAppInfo` 20 B. Bibliotecas enlazadas por stubs (nunca
empaquetados): libCoreFramework.A.so, libAppFramework.A.so, libecpp-ne.so.4; real: libc.so.2.

Datos de libAppFramework relevantes (`../04_analysis/LIBAPPFRAMEWORK_ANALISIS.md`, estático):
- `Delegate::empty()` es cierto si object o stub son 0: el object puede ser cualquier
  puntero no nulo. Los trampolines usan como object una entrada `{kind, id}` propia.
- `addHandler(id, d)` inserta en un mapa de PluginApp (+72); `invokeCommand` lo busca en
  cada despacho y devuelve 0 si no hay handler.
- `addDataUpdateHandler(id, d)` (mapa +120) **no se importa**: se resuelve con
  `dlsym(dlopen(0, 2), ...)` como hace AAPlugin con `vehicle.location`; si falta, los
  data updates no se registran. check_elf rechaza una importación directa.
- `PluginApp::start` lee DescFile en el bucle de arranque de HmiMain (§8.1): el XML
  debe estar en flash.

HmiMain no ejecuta constructores estáticos de plugins (lección cic-aa-plugin v25):
globales solo POD con inicialización cero o constante; check_elf rechaza `.ctors`.
gcc 3.3.5 prohíbe convertir `void*` a puntero a función: usar memcpy.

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

## Foco de estado y listas nativas (QNX emulado, 2026-12-03)

Verificado en IDEmu (HmiMain E9x, `REMOTE_HMI=aktiv`). Sin prueba de coche.

**Foco.** `PluginApp::addHandler(unsigned comp, unsigned type, const Delegate&)`
(libAppFramework 0xb568, mapa `Map<Pair<uint,uint>,Delegate>` en +144) con
`comp` = id del `hmiState` y `type` = 1 se invoca al entrar en el estado. El
bootstrap lo registra para el estado Apps (10) con el mismo handler que Abrir (101, ya sin botón), así
que el runtime se carga al entrar sin pulsar nada. Patrón tomado de la referencia
NBT (`SecurityMenu`, solo como pista de semántica). No se usó el contenido del
Parcel de foco; el handler es idempotente (segunda apertura = `open` sin `attach`).

**Rellenar una `raListModel`.** Todo resuelto con `dlsym` desde el runtime; si falta
un símbolo no se toca el HMI.

| Pieza | Símbolo / layout |
|---|---|
| Mapa de celdas | `Map<unsigned,Variant>`: ctor `_ZN3bmw3MapIjNS_7VariantEEC1Ei(map, 10)`, 24 B; `operator[](const unsigned&)` devuelve `Variant&` |
| Celda | `Variant` = un puntero a `IObjectContainer`; se asigna el puntero en la celda vacía |
| Texto | `ObjectContainer<BasicString<ushort>>`: 8 B (`new`), vptr = `_ZTVN3bmw7Variant15ObjectContainerINS_11BasicStringItEEEE` + 8 (exportada por HmiMain), `BasicString<ushort>` en +4 (`_ZN3bmw11BasicStringItEC1EPKt`); `type()` = 37; `clone()` hace `new(8)` y copia +4 |
| Tabla | `DataTableBase(Map*, columnas)` (libCoreFramework 0x1106c, 14 B); clave de celda = fila * columnas + columna |
| Envío | `PluginApp::updateModel(unsigned, const DataTableBase&)` (libAppFramework 0xae92) |

Probado con 1 columna y 3 filas de texto ASCII ampliado a UTF-16; el HMI muestra
la lista. El mapa se conserva (no se destruye tras `updateModel`): no se ha
verificado si HmiMain copia la tabla, ni el refresco repetido, ni listas vacías.

**Selección.** `<list model="103" action="111">` invoca la acción 111 con un Parcel
de 6 B, big-endian: `u16` id de acción (`006f`) + `u32` fila desde 0. Observado
con las tres filas: `00000000`, `00000001`, `00000002`. Lectura segura del Parcel en
pruebas: `Parcel::size() const` y `Parcel::operator[](unsigned)`.
