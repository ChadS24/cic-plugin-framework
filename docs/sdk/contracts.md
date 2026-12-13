# Contratos propuestos V1

En 0.8.5 están implementados el cargador, el runtime y los módulos native.
Los contratos C vigentes se encuentran en include/cicfw. Las propuestas de
servicios más abajo no implican disponibilidad. Ver la [extensión de página
BMW](../hmi-native.md) y sus [límites de validación](../hmi-validation.md).

## Bootstrap -> runtime

Implementado en `include/cicfw/runtime.h` (Tarea 1; no congelado hasta superar las
puertas de coche). Símbolo C `cicfw_runtime_query` (`CICFW_RUNTIME_QUERY_SYMBOL`),
sin constructores con efectos externos; devuelve `const CicFwRuntimeV1 *` propiedad
del runtime, válido hasta fin de proceso:

| Campo | Tipo | Regla de validación (`cicfw_validate_runtime`) |
|---|---|---|
| `abi_major` | uint32 | == `CICFW_RUNTIME_ABI_MAJOR` (1), si no INCOMPATIBLE |
| `struct_size` | uint32 | >= sizeof(CicFwRuntimeV1), si no INVALID; mayor = ampliación aceptada |
| `capabilities` | uint32 | bits no ofrecidos por el bootstrap -> INCOMPATIBLE |
| `attach(context, native_app)` | CicFwStatus | obligatorio |
| `open(context)` | CicFwStatus | obligatorio |
| `shutdown(context)` | void | obligatorio |
| `dispatch(context, kind, id, parcel)` | int32 (1 = atendido) | obligatorio |

Estados: `CICFW_OK` 0, `UNAVAILABLE` -1, `INCOMPATIBLE` -2, `INVALID` -3, `BUSY` -4,
`INTERNAL` -5. Tipos de evento: `CICFW_EV_ACTION` 1, `CICFW_EV_DATA_UPDATE` 2,
`CICFW_EV_KEY` 4, `CICFW_EV_VISIBILITY` 5 y `CICFW_EV_CAPABILITIES` 6.
El foco 3 lo sintetiza el runtime para módulos al volver a su página.

`attach(context, native_app)` recibe dos handles prestados, conservados hasta shutdown.
Solo el adaptador runtime interpreta native_app como objeto BMW. context identifica
la instancia del bootstrap, no un puntero a estructuras públicas de BMW.
attach no lanza excepciones ni inicia trabajo bloqueante. Devolver `CICFW_OK` es el
compromiso: desde ahí el runtime mantiene su contexto y comunica problemas mediante
un estado degradado. Un attach fallido no debe dejar referencias ni trabajo pendiente;
el loader no vuelve a llamarlo hasta reiniciar. query no registra callbacks ni tareas;
el loader mantiene cargado hasta fin de proceso incluso un ELF cuyo descriptor rechaza.
shutdown se ejecuta en el hilo HMI y cancela el uso de la app antes de destruirla.

Máquina de estados del loader (`src/bootstrap/loader.c`, tests en `tests/host/`):

| Estado | Abrir | dispatch | shutdown |
|---|---|---|---|
| EMPTY | carga; si falta archivo -> UNAVAILABLE y sigue EMPTY (reintento) | ignorado (0) | -> SHUTDOWN |
| REJECTED | devuelve el error guardado; sin recarga (reiniciar) | ignorado | -> SHUTDOWN, sin callback |
| ATTACHED | `open(context)` | `dispatch(...)` | `shutdown(context)` una vez |
| SHUTDOWN | UNAVAILABLE | ignorado | sin efecto |

Símbolo ausente, descriptor nulo/inválido/incompatible o attach fallido -> REJECTED.
No existe dlclose: ningún ELF se descarga.

Eventos: el bootstrap registra en la factory un trampolín por cada ID reservado de
`CFW.xml` (`src/bootstrap/reserved.h`): acciones 110-117 y, si el perfil exporta
`addDataUpdateHandler` (resuelto por dlsym), data updates 230-243. El trampolín
reenvía `(kind, id, Parcel prestado)` solo en ATTACHED. El runtime no llama a
addHandler; el Parcel es opaco fuera del adaptador CIC y válido solo en la llamada.
No hay un SDK de menús dentro del bootstrap. El descriptor propio de runtime no es
pluginAppInfo y no utiliza sus palabras opacas para versionado.

Carga en segundo plano: el bootstrap llama `attach` sin `open` (`cicfw_loader_attach`)
desde un `PluginApp::post` en el hilo HMI; el primer `open` llega al entrar en Apps.
El runtime no debe suponer que `open` sigue a `attach` de inmediato.

## Runtime -> módulo

Implementado en `include/cicfw/module.h` (V1 desde ABI de framework 2, ampliado hasta ABI 4).
Símbolo C `cicfw_module_query` -> `CicFwModuleV1 {abi_major, struct_size, init,
shutdown, rows, select, event}`. El runtime da `CicFwHostV1 {refresh,
enter_fullscreen, leave_fullscreen, set_message, log, parcel_bytes, dir,
native_app}` como prefijo. Le siguen capabilities, gfx_library, request_leave_fullscreen, data_dir, spawn_logged y hmi_page. Verificar struct_size antes de leer cada extensión. Detalle y reglas en [plugins](../plugins.md), "Tipos".

### Logging (ABI de framework 4)

- `host->log(ctx, text)` encola una línea en
  `/mnt/hbdebug/cicfw/logs/<id>/plugin.log`. El framework elige el ID a partir
  del módulo cargado y escribe en segundo plano.
- `host->spawn_logged(ctx, path, argv)` añade stdout y stderr del hijo al
  mismo fichero. Se invoca desde un worker y devuelve un PID esperable.
  El worker puede conservar la función y su contexto hasta terminar la
  limpieza de sus hijos. El campo se comprueba por `struct_size`.
- Los plugins `exec` abiertos desde Apps también escriben en su fichero.
  El runtime escribe en `/mnt/hbdebug/cicfw/logs/framework.log`.
- El instalador conserva la estructura en `CFWLOGS/` en el USB. Con
  `CFW/logs_only`, la inserción solo hace esa copia. Una segunda copia actualiza
  los mismos destinos. Los ficheros del CIC acumulan sesiones.

Orden: query -> validación (abi_major, struct_size, funciones obligatorias) -> init
-> (rows/select/event)* -> shutdown. shutdown al borrar el plugin o al cerrar el
runtime, sin descargar el ELF. Todas las llamadas al módulo en el hilo HMI, nunca
a la vez; `refresh` se acepta desde cualquier hilo. Las filas se publican en la
lista reservada 103 y la pantalla completa es el terminalUI reservado 20: el módulo
no recibe IDs BMW arbitrarios. Una instancia por app.

## Niveles de módulo

Ver diseño, "Niveles de módulo y modelo de confianza". En el descriptor de módulo:
- Sin `CICFW_CAP_NATIVE`: el módulo solo usa `CicFwHostV1`. El runtime no le
  entrega handles BMW.
- Con `CICFW_CAP_NATIVE`: el descriptor incluye perfil HmiMain requerido. Si no
  coincide con el detectado, estado incompatible y ningún callback. El runtime le da
  el handle nativo prestado; el módulo restaura todo parche en close/destroy.
- Ninguno de los dos está aislado: un módulo cargado tiene el acceso de HmiMain.
  Solo módulos propios revisados. V1 implementa `type=native` con un único nivel:
  todo módulo native recibe `native_app`; `CICFW_CAP_NATIVE` y el perfil HmiMain
  quedan para cuando exista un caso real (AA).
## Datos y propiedad

- API C con enteros de ancho fijo y estructuras con tamaño explícito.
- Handles opacos; ningún contenedor STL o clase BMW cruza la frontera.
- UTF-8 con longitud explícita y límites; host copia al aceptar contenido UI.
- Quien asigna memoria la libera en su lado. No devolver char* que deba liberar el otro.
- Los callbacks reciben datos prestados válidos solo durante la llamada.
- Estados distintos: OK, no disponible, incompatible, inválido, ocupado y error interno.
- Sin excepciones entre módulos; callbacks no bloqueantes y sin acceso directo al HMI.

## Catálogo HDD

`apps/<id>/<version>/plugin.ini` usa formato INI pequeño (ver [plugins](../plugins.md)):
id, nombre, versión, tipo, `exec`/`lib` y `min_framework`. Solo se acepta un basename local;
se rechazan rutas absolutas, `..`, duplicados y metadatos demasiado grandes.
`apps/<id>/active` selecciona versión. El ELF solo se carga al abrir la app.
Metadatos y archivos de activación tienen límites antes de leer/asignar memoria.
Los límites concretos se congelan con fixtures de la tarea de catálogo.

V1 no ofrece unload en caliente. Versiones incompatibles aparecen como no disponibles
sin invocar sus callbacks. Los fallos durante dlopen de ELF válido y código de terceros
no están aislados; solo módulos propios revisados.

## Servicios

Proceso externo comunicado por IPC local. El módulo UI nunca espera una respuesta
de diagnóstico en el hilo HMI. Protocolo con versión, longitud máxima y request ID;
resultados con timestamp monotónico, estado y unidad. Un timeout invalida el valor.
El contrato de diagnóstico/EDIABAS se especificará en su proyecto, no en esta V1.

### Extensión SDK3 (CFW 0.6)

`module.h` mantiene ABI mayor V1 y añade campos al final del host: capacidades
KEY/VISIBILITY, ruta del proveedor gráfico, petición asíncrona de salida y
directorio de datos estable por plugin. Comprobar `struct_size` antes de leerlos.
Los eventos KEY4 transportan `CicFwKeyEventV1` prestado (no Parcel); VISIBILITY5
lleva id0/1 y NULL. La biblioteca C ABI V1 `gfx.h` vive en HDD, solo para procesos
renderizadores. Contratos y límites: [SDK3 gráfico/entrada](gfx-input.md).

## Apertura diferida (contraste con Android Auto)

Factory: construir app y registrar handler mínimo, sin acceder a HDD. Primera
pulsación: cargar/validar/attach y después open(context) explícito. Pulsaciones
posteriores llaman open sobre la misma instancia; no repiten attach. Si no había
archivo o dlopen falló se admite reintento. Un ELF incompatible cargado requiere
reinicio. El runtime no depende de recibir un evento de foco anterior a su carga.
