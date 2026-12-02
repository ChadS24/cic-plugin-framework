# Contratos propuestos V1

Estado: bootstrap -> runtime implementado (Tarea 1, solo build y tests host); el resto
es diseño. Nada está congelado hasta superar las puertas de coche.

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
`INTERNAL` -5. Tipos de evento: `CICFW_EV_ACTION` 1, `CICFW_EV_DATA_UPDATE` 2.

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

## Runtime -> módulo

Símbolo C `cicfw_module_query`. Descriptor versionado y con tamaño, ID estable,
capacidades requeridas y callbacks create/open/event/close/destroy.
El runtime proporciona `CicFwHostV1`: log, solicitar cambio de vista, establecer
contenido de lista/detalle, suscribir servicio y cancelar suscripciones.
Todos los callbacks UI y las llamadas a host UI se ejecutan en el hilo HMI.

Las apps usan claves lógicas de control propias; el host las traduce a los IDs del
XML reservado. No se entrega un updateModel arbitrario contra cualquier ID BMW.
Cada app crea como máximo una instancia en V1; open/close pueden repetirse.
Orden: query -> validación -> create -> (open -> event* -> close)* -> destroy.
destroy ocurre durante cierre del runtime, sin descargar el ELF.

## Niveles de módulo

Ver diseño, "Niveles de módulo y modelo de confianza". En el descriptor de módulo:
- Sin `CICFW_CAP_NATIVE`: el módulo solo usa `CicFwHostV1`. El runtime no le
  entrega handles BMW.
- Con `CICFW_CAP_NATIVE`: el descriptor incluye perfil HmiMain requerido. Si no
  coincide con el detectado, estado incompatible y ningún callback. El runtime le da
  el handle nativo prestado; el módulo restaura todo parche en close/destroy.
- Ninguno de los dos está aislado: un módulo cargado tiene el acceso de HmiMain.
  Solo módulos propios revisados. V1 implementa únicamente el nivel SDK.
## Datos y propiedad

- API C con enteros de ancho fijo y estructuras con tamaño explícito.
- Handles opacos; ningún contenedor STL o clase BMW cruza la frontera.
- UTF-8 con longitud explícita y límites; host copia al aceptar contenido UI.
- Quien asigna memoria la libera en su lado. No devolver char* que deba liberar el otro.
- Los callbacks reciben datos prestados válidos solo durante la llamada.
- Estados distintos: OK, no disponible, incompatible, inválido, ocupado y error interno.
- Sin excepciones entre módulos; callbacks no bloqueantes y sin acceso directo al HMI.

## Catálogo HDD

`apps/<id>/<version>/module.ini` usa formato INI pequeño: ID, nombre UTF-8, versión,
ABI mayor requerida, capacidades y basename ELF. Solo se acepta un basename local;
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

## Apertura diferida (contraste con Android Auto)

Factory: construir app y registrar handler mínimo, sin acceder a HDD. Primera
pulsación: cargar/validar/attach y después open(context) explícito. Pulsaciones
posteriores llaman open sobre la misma instancia; no repiten attach. Si no había
archivo o dlopen falló se admite reintento. Un ELF incompatible cargado requiere
reinicio. El runtime no depende de recibir un evento de foco anterior a su carga.
