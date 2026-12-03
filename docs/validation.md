# Matriz de validación

Ninguna puerta de coche pasada. Columna Estado: evidencia de build, host y las
pruebas expresamente identificadas como QNX emulado (IDEmu).

| Puerta | Evidencia requerida | Qué no demuestra | Estado |
|---|---|---|---|
| ABI/build | ELF SH4 LE 32 bits, exports, offsets 12/16, descriptor 20 B, dependencias | arranque en otras variantes | build OK 2026-12-03 (receipt, check_elf); carga nativa en emulador |
| Presupuesto | bytes stripped y ocupación real de flash; df actual | caber en otros CIC | 7658 B en build (con lista y foco); df real pendiente |
| Factory | app nativa válida y sin updateModel prematuro | todas las transiciones HMI en vehículo | Apps y pantalla con Abrir/Prueba en QNX emulado; runtime cargado por foco del estado Apps sin pulsar Abrir (emulado); coche pendiente |
| HDD ausente | arranque frío, pantalla básica, resto HMI operativo | persistencia/latencia de un HDD | QNX emulado: fallback y reintento sin reiniciar tras aportar runtime mediante RAM; coche pendiente |
| Runtime incorrecto | rechazo ABI y fallback; sin callbacks parciales | aislamiento de código malicioso | tests host; coche pendiente |
| Lista nativa | DataTable/Parcel CIC, selección y refresco en coche | creación arbitraria de estados | QNX emulado 2026-12-03: 3 filas de texto desde el runtime y selección (Parcel `u16 acción + u32 fila`) verificadas; refresco, lista vacía y coche pendientes; ver abi/cic-sh4.md |
| Módulos | ejemplo añadido solo en HDD; duplicados/incompatibles rechazados | diagnóstico real | no iniciado |
| Ciclo de vida | abrir/cerrar/MENU/volver, servicio caído, reinicio | hot unload | host; QNX emulado: attach único y open repetido; cierre nativo/vehículo pendiente |
| Rollback | activar versión anterior y reiniciar sin cambiar flash | durabilidad a corte eléctrico | no iniciado |
| Trampolines/eventos | botón Prueba -> `disp 1 0110` en probe.log; data updates con perfil que exporte addDataUpdateHandler | semántica de cada Parcel | Prueba/acción 110 verificada en HMI emulado; sensores y coche pendientes |
| XML reservado | `Apps` visible con XML completo; si no, con XML seguro | uso real de cada modelType | check_xml y pantalla XML completa en QNX emulado con REMOTE_HMI=aktiv; coche pendiente |
| LVGL autónomo | demo real en memoria, límites/stride/BGRA/RGB565, alternancia VFB/fallos, ELF SH4 ejecutable | visibilidad, fluidez o recuperación en vehículo | host/build OK; QNX emulado 2026-12-03: dibujo RGB, SID 66/67, salida normal rc=0, exclusión y SIGTERM con limpieza; coche pendiente; ver gfx-lvgl.md |

Pruebas host para validadores y secuencias de callbacks con mocks; no emular clases
BMW inventando layouts. Pruebas ELF separadas de tests host. Recibos de coche con
firmware/perfil, hashes de artefactos, espacio antes/después y observación exacta.

Captura histórica: `../04_analysis/usb_results/2026-11-03_trial_v3_hmi_identity_failure/space.txt`
línea 15 EFS_RO: total 65024, usado 63973, libre 1050, uso 99%. Línea 7 hbdebug:
total 337264, libre 320586. Unidades interpretadas como KiB; conservar salida original.
Es evidencia histórica, no capacidad libre actual ni presupuesto autorizado a consumir.
