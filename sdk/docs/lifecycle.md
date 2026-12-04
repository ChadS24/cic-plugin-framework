# Ciclo de vida, iDrive y foco

La plantilla suministra infraestructura de aplicación. Su separación de procesos
es parte del comportamiento que debes conservar al editar `app.c` y `app.h`.

| Responsable | Trabajo permitido | Límite |
|---|---|---|
| Adaptador native en HmiMain | Callbacks del módulo, entrada normalizada, visibilidad y coordinación | Sin UI/LVGL, E/S bloqueante ni esperas de procesos |
| Renderer | Contexto gráfico, LVGL, componentes y callbacks `app_*` | Un único hilo propietario de UI; no llamadas desde trabajadores |
| Recuperador | Liberar/restaurar el overlay si muere el renderer | Debe funcionar sin cargar UI/LVGL |
| Trabajo de datos específico | Lecturas o cálculo autorizados fuera de HmiMain/UI | Entregar copias acotadas; no compartir objetos LVGL ni punteros prestados |

## Arranque y cierre

El runtime inicia el módulo y le presta servicios durante su vida. El adaptador
coordina renderer y recuperación; el renderer crea el contexto y llama a
`app_init`. Durante su ejecución despacha entrada y llama a `app_tick`. Al cerrar,
`app_shutdown` termina trabajo propio y libera sus recursos antes de destruir UI.
Conserva las rutas de error de inicialización y muerte de procesos.

No retengas `parcel` ni el puntero de un evento después de un callback del módulo.
Copia los campos necesarios a un mensaje de tamaño conocido. Respeta
`struct_size`, capacidades y funciones opcionales en [module.h](../include/cicfw/module.h).
No reconstruyas estructuras BMW ni transfieras propiedad de memoria entre procesos.

Si añades un trabajador, define antes quién lo inicia, cómo recibe parada y quién
lo espera fuera del hilo HMI. Revoca sus llamadas a servicios del host antes de
terminar shutdown. No descargues bibliotecas mientras haya referencias vivas.
Una cola debe tener límite y política de saturación; para telemetría es preferible
la última instantánea válida a una cola creciente de lecturas obsoletas.

## Entrada común

La estructura pública es `CicFwKeyEventV1`, con `struct_size`, `key`, `steps` y
`pressed`. No inventes códigos: usa `CICFW_KEY_*` de la cabecera.

- Releases (`pressed=0`) y giros de cero pasos no ejecutan acciones.
- El trabajo por evento está acotado: el componente limita pasos a 32.
- Giro cambia la selección; PUSH activa. Una lista vacía no activa ninguna fila;
  los extremos no desbordan ni reinician la selección.
- Un modal tiene prioridad y empieza en Cancelar. PUSH confirma o cancela la
  opción seleccionada. BACK cancela el modal.
- Después del modal, BACK cierra la vista secundaria y emite `CICFW_UI_BACK`.
  Sin nada que cerrar emite `CICFW_UI_EXIT` para regresar a Apps.

El renderer permite `app_key` para teclas específicas antes de la navegación
común, pero BACK siempre llega a esta última. No consumas todas las teclas para
implementar tu propia navegación; perderías estas garantías.

## Visibilidad y foco

La visibilidad viene del adaptador, no de una tecla MENU inventada. Respeta las
notificaciones reales de ocultación/retorno al cambiar a otra pantalla, MENU o
PDC. El renderer no debe reclamar repetidamente el overlay mientras está oculto.
La app no modifica ese contrato desde `app_key`.

Verifica pérdida/retorno de foco también durante arranque y cierre; matar un
renderer no puede dejar el overlay retenido. El recuperador debe poder limpiar
sin UI ni LVGL disponibles. No sustituyas esos casos por un cierre normal.

## Datos y evidencia

La plantilla usa datos locales/demo. Para datos reales define origen, permiso,
frecuencia, timeout, validez/caducidad y parada antes de implementar. Una lectura
ausente se representa como inválida mediante la API de componentes. No escribas
en ECUs ni añadas diagnosis como consecuencia implícita de una pantalla.

Las pruebas host verifican lógica y representación. La compilación SH4 verifica
el destino y sus enlaces; ninguna prueba acredita foco, entrada, overlay o
diagnóstico en vehículo real. Registra por separado cada entorno comprobado.
