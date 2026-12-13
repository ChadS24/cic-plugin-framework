# Pantallas BMW de CFW 0.8.5

> **Rama feature/native-hmi.** La [guía de entradas directas](rutas-hmi.md) describe la variante sin Apps. Las menciones a Apps corresponden al paquete estándar o a pruebas anteriores. En el laboratorio actual CFS inicia la carga en segundo plano y los plugins se gestionan desde Ajustes CFW.

La versión [1512d58](https://github.com/josemalm32/cic-plugin-framework/commit/1512d586138ce329c145ba8294c77f9f5fe0ea59) permite que el módulo activo publique una pantalla BMW compartida. El firmware interpreta una estructura XML fija. Los módulos cambian los valores en ejecución. La investigación de [una descripción independiente por módulo](abi/hmi-plugin-resources.md) continúa.

## Qué interfaz elegir

| Necesidad | Implementación | Límite |
|---|---|---|
| Menú de un plugin | Estado 10, `rows` y `select` | Lista de una columna y etiqueta de estado |
| Pantalla BMW con controles adicionales | Estado 30, `hmi_page` | Orden, cantidad de controles e iconos fijos |
| Dibujo propio a pantalla completa | Estado 20, `enter_fullscreen` y [renderer](sdk/gfx-input.md) | El renderer gestiona dibujo y recuperación del overlay |
| Una entrada BMW por cada aplicación | Investigación del gestor local | Sin API de registro independiente en este build |

La demo simula un reproductor. No abre un flujo de audio, controla Spotify ni registra una fuente multimedia. La página puede usarse sin tráfico CAN. La presencia de modelos de datos reservados no acredita que el coche entregue datos.

## De la carga al primer botón

1. HmiMain lee el [manifiesto](../packaging/flash/CFW.manifest) y el [XML](../packaging/flash/CFW.xml). La fábrica `cf_create` de [bootstrap.cpp](../src/bootstrap/bootstrap.cpp) construye una sola `bmw::PluginApp` con las dependencias y parámetros recibidos de BMW. Conserva los manejadores de acciones y foco.
2. El [loader](../src/bootstrap/loader.c) obtiene `cicfw_runtime_query` del HDD por apertura o carga diferida. El runtime resuelve los símbolos BMW, prepara el catálogo y recibe las capacidades. El autoarranque espera esa negociación. Ver [estados de carga](sdk/contracts.md).
3. [modules.c](../src/runtime/modules.c) carga el módulo, valida `cicfw_module_query` y le entrega un host con contexto por módulo. `init` prepara su estado. `rows` genera la lista y el runtime añade Volver. Las bibliotecas permanecen cargadas hasta finalizar el proceso.
4. Una selección en la lista llega por 111. [runtime.c](../src/runtime/runtime.c) extrae la fila y llama a `select`. El módulo prepara `CicFwHmiPageV1` y llama a `hmi_page`. El adaptador publica el booleano y los siete textos. Al abrir se reserva el módulo activo en `g_full`, se marca `g_native_page` y se difiere el evento 32 hasta liberar el mutex. Esto permite la reentrada de foco.
5. Una acción 113–117 llega a `event`. El módulo interpreta el ID, modifica su estado y vuelve a publicar la página completa. Al estar ya abierta, se actualizan los modelos sin volver a navegar. `render` vuelve a obtener las filas. El modelo 103 es común a ambas listas.
6. Volver en la lista o `hmi_page(ctx, NULL)` solicita el evento 24. Al recuperar el foco de Apps, `rt_open` notifica visibilidad 0, libera la pantalla y entrega `CICFW_MOD_EV_FOCUS` con ID 1. La demo vuelve a su menú. Queda por comprobar el orden de foco y Back físico en CIC. `g_entering` permite ignorar una apertura transitoria durante la entrada.

## Inventario del XML

| Estado o componente | ID | Modelo | Acción o evento |
|---|---:|---|---|
| Apps | 10 | título fijo | foco de entrada al runtime |
| Lista Apps / etiqueta | 14 / 12 | 103 / 102 | 111 / sin acción |
| Terminal | 20 | propiedad 26 con valor `2,0,8` | 112, evento 23 → acción 21 |
| Página con barra | 30 | 150 título | evento 32 → acción 31 |
| Etiqueta / separador | 33 / 34 | 151 / ninguno | sin acción |
| Botón | 35 | 152 | 113 `CICFW_HMI_BUTTON` |
| Opción | 36 | 157 booleano y 153 texto | 114 `CICFW_HMI_RADIO` |
| Lista de la página | 37 | 103 | 111 → `select` |
| Herramienta 1 | 38 | 158 icono 56992 y 154 ayuda | 115 `CICFW_HMI_TOOL1` |
| Herramienta 2 | 39 | 159 icono 57350 y 155 ayuda | 116 `CICFW_HMI_TOOL2` |
| Herramienta 3 | 40 | 160 icono 56991 y 156 ayuda | 117 `CICFW_HMI_TOOL3` |
| Retorno a Apps | 10 | — | evento 24 → acción 22 |

101 y 110 continúan reservados sin botón visible en esta versión. Los modelos 230–243 y sus tipos están en [reserved.h](../src/bootstrap/reserved.h). Los iconos son referencias preinstaladas de PIM. El aspecto y la correspondencia visual con anterior, pausa y siguiente están pendientes.

## Contrato de un plugin

Distinguir ABI de framework 4, ABI de módulo 1 y versión de entrega 0.8.5. `min_framework=4` por sí solo también acepta 0.8.4. La extensión está al final de [CicFwHostV1](../include/cicfw/module.h). Comprobar primero el tamaño, después el puntero y el bit de capacidad. Ofrecer el menú normal si falta soporte. La demo conserva `min_framework=2` gracias a esta comprobación.

```c
#include <stddef.h>
#include "cicfw/module.h"

int mostrar_pista(const CicFwHostV1 *h, const char *titulo, int pausa)
{
    CicFwHmiPageV1 p = {0};
    if (!h || h->struct_size < offsetof(CicFwHostV1, hmi_page)
                              + sizeof h->hmi_page ||
        !h->hmi_page || !(h->capabilities & CICFW_HOST_CAP_HMI_PAGE))
        return -1;
    p.title = "Musica";
    p.label = titulo;
    p.button = pausa ? "Reproducir" : "Pausa";
    p.radio = "Repetir";
    p.checked = 0;
    p.tooltip[0] = "Anterior";
    p.tooltip[1] = p.button;
    p.tooltip[2] = "Siguiente";
    return h->hmi_page(h->ctx, &p);
}
```

- Invocar desde `select` o `event` de tipo `CICFW_MOD_EV_ACTION` en el hilo HMI. El contexto es el recibido del host. `init`, `rows`, temporizadores y workers quedan fuera del contrato. `refresh` repinta la lista, sin volver a enviar los campos de la página. Un progreso periódico autónomo requeriría trabajo adicional.
- Los textos UTF-8 son prestados durante la llamada. Cada publicación reemplaza todos los campos. `NULL` en una cadena la vacía. [cic_hmi.c](../src/runtime/cic_hmi.c) usa un búfer de 96 unidades UTF-16 incluido el terminador y conversión limitada al BMP. Las filas admiten 64 bytes incluido el terminador, hasta 32 filas del módulo. Respetar siempre el máximo recibido.
- `0` indica solicitud enviada. `-1` puede indicar falta de capacidad, turno incorrecto, módulo inactivo, otra pantalla ocupada, retorno sin página o fallo del adaptador booleano. El bit 4 se anuncia desde el bootstrap al registrar la entrada mediante mapas. La disponibilidad de `updateModel(unsigned,bool)` se comprueba por separado al publicar.
- Al cambiar de página, devolver `CICFW_SEL_STAY` y adaptar `rows` al nuevo contexto. La opción de selección requiere que el módulo actualice `checked`. Para volver mediante una acción, pasar `NULL` como página. Evitar pedir simultáneamente pantalla completa.
- Las operaciones lentas van fuera de HmiMain. El contrato de registro y procesos hijos figura en [SDK](sdk/contracts.md). No conservar un Parcel pasado a un callback.

Ver [demo completa](../examples/native-demo/native_demo.c), [prueba con host simulado](../tests/host/test_modules.c) y [procedimiento de validación](hmi-validation.md).


Consulta [los componentes nativos y sus variantes](componentes-cic.md) y [la guía de iconos preinstalados](recursos-cic.md).
