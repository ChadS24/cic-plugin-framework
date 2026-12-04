/*
 * CIC framework: contrato bootstrap -> runtime, V1.
 *
 * Estado: propuesto en Tarea 1. No congelado hasta superar las puertas de coche.
 * C89 compatible (ntosh-gcc 3.3.5). Sin tipos BMW, STL ni excepciones.
 */
#ifndef CICFW_RUNTIME_H
#define CICFW_RUNTIME_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CICFW_RUNTIME_ABI_MAJOR 1u
#define CICFW_RUNTIME_QUERY_SYMBOL "cicfw_runtime_query"

/* Estados comunes (contracts.md, "Datos y propiedad"). */
typedef int32_t CicFwStatus;
#define CICFW_OK            0
#define CICFW_UNAVAILABLE  -1
#define CICFW_INCOMPATIBLE -2
#define CICFW_INVALID      -3
#define CICFW_BUSY         -4
#define CICFW_INTERNAL     -5

/* Capacidades que el runtime exige al bootstrap. Bits desconocidos -> incompatible. */
#define CICFW_CAP_NONE 0u

/* Tipos de evento reenviados por los trampolines del bootstrap. */
#define CICFW_EV_ACTION      1u /* raAction (addHandler(id)) */
#define CICFW_EV_DATA_UPDATE 2u /* raDataRequestModel (addDataUpdateHandler) */
#define CICFW_EV_KEY          4u /* normalized CicFwKeyEventV1, borrowed */
#define CICFW_EV_VISIBILITY   5u /* terminal focus bool from native Map field4 */
#define CICFW_EV_CAPABILITIES 6u /* bootstrap input capability bits, parcel=NULL */

/*
 * Descriptor devuelto por cicfw_runtime_query. Lo posee el runtime y vive hasta
 * fin de proceso (el ELF nunca se descarga).
 *
 * attach: context y native_app son prestados hasta shutdown. Solo el adaptador
 *   runtime interpreta native_app. Devuelve CICFW_OK tras el primer registro de
 *   handler (compromiso); antes de él, un fallo no deja registros ni referencias.
 * open:   apertura explícita, hilo HMI, repetible.
 * shutdown: hilo HMI; cancela uso de la app antes de destruirla.
 * dispatch: hilo HMI; evento de un ID reservado. parcel es un bmw::Parcel prestado
 *   solo durante la llamada (opaco fuera del adaptador). Devuelve 1 si lo atiende.
 */
typedef struct CicFwRuntimeV1 {
    uint32_t abi_major;
    uint32_t struct_size;
    uint32_t capabilities;
    CicFwStatus (*attach)(void *context, void *native_app);
    CicFwStatus (*open)(void *context);
    void (*shutdown)(void *context);
    int32_t (*dispatch)(void *context, uint32_t kind, uint32_t id, const void *parcel);
} CicFwRuntimeV1;

typedef const CicFwRuntimeV1 *(*CicFwRuntimeQueryFn)(void);

#ifdef __cplusplus
}
#endif

#endif
