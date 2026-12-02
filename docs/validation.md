# Matriz de validación

Ninguna puerta de coche pasada. Columna Estado: solo evidencia de build/host.

| Puerta | Evidencia requerida | Qué no demuestra | Estado |
|---|---|---|---|
| ABI/build | ELF SH4 LE 32 bits, exports, offsets 12/16, descriptor 20 B, dependencias | arranque real | build OK 2026-12-02 (receipt, check_elf) |
| Presupuesto | bytes stripped y ocupación real de flash; df actual | caber en otros CIC | 7339 B en build; df real pendiente |
| Factory | app nativa válida y sin updateModel prematuro | navegación de menús | código; coche pendiente |
| HDD ausente | arranque frío, pantalla básica, resto HMI operativo | runtime recuperable sin reiniciar | test host (reintento); coche pendiente |
| Runtime incorrecto | rechazo ABI y fallback; sin callbacks parciales | aislamiento de código malicioso | tests host; coche pendiente |
| Lista nativa | DataTable/Parcel CIC, selección y refresco en coche | creación arbitraria de estados | no iniciado |
| Módulos | ejemplo añadido solo en HDD; duplicados/incompatibles rechazados | diagnóstico real | no iniciado |
| Ciclo de vida | abrir/cerrar/MENU/volver, servicio caído, reinicio | hot unload | tests host del loader; coche pendiente |
| Rollback | activar versión anterior y reiniciar sin cambiar flash | durabilidad a corte eléctrico | no iniciado |
| Trampolines/eventos | botón Prueba -> `disp 1 0110` en probe.log; data updates con perfil que exporte addDataUpdateHandler | semántica de cada Parcel | tests host; coche pendiente |
| XML reservado | `Apps` visible con XML completo; si no, con XML seguro | uso real de cada modelType | check_xml en build |
| LVGL autónomo | demo real en memoria, límites/stride/BGRA/RGB565, alternancia VFB/fallos, ELF SH4 ejecutable | visibilidad, fluidez o recuperación real en CIC | host/build OK; coche pendiente; ver gfx-lvgl.md |

Pruebas host para validadores y secuencias de callbacks con mocks; no emular clases
BMW inventando layouts. Pruebas ELF separadas de tests host. Recibos de coche con
firmware/perfil, hashes de artefactos, espacio antes/después y observación exacta.

Captura histórica: `../04_analysis/usb_results/2026-11-03_trial_v3_hmi_identity_failure/space.txt`
línea 15 EFS_RO: total 65024, usado 63973, libre 1050, uso 99%. Línea 7 hbdebug:
total 337264, libre 320586. Unidades interpretadas como KiB; conservar salida original.
Es evidencia histórica, no capacidad libre actual ni presupuesto autorizado a consumir.
