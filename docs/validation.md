# Matriz de validación

Nada en esta matriz consta como pasado en el nuevo repositorio.

| Puerta | Evidencia requerida | Qué no demuestra |
|---|---|---|
| ABI/build | ELF SH4 LE 32 bits, exports, offsets 12/16, descriptor 20 B, dependencias | arranque real |
| Presupuesto | bytes stripped y ocupación real de flash; df actual | caber en otros CIC |
| Factory | app nativa válida y sin updateModel prematuro | navegación de menús |
| HDD ausente | arranque frío, pantalla básica, resto HMI operativo | runtime recuperable sin reiniciar |
| Runtime incorrecto | rechazo ABI y fallback; sin callbacks parciales | aislamiento de código malicioso |
| Lista nativa | DataTable/Parcel CIC, selección y refresco en coche | creación arbitraria de estados |
| Módulos | ejemplo añadido solo en HDD; duplicados/incompatibles rechazados | diagnóstico real |
| Ciclo de vida | abrir/cerrar/MENU/volver, servicio caído, reinicio | hot unload |
| Rollback | activar versión anterior y reiniciar sin cambiar flash | durabilidad a corte eléctrico |

Pruebas host para validadores y secuencias de callbacks con mocks; no emular clases
BMW inventando layouts. Pruebas ELF separadas de tests host. Recibos de coche con
firmware/perfil, hashes de artefactos, espacio antes/después y observación exacta.

Captura histórica: `../04_analysis/usb_results/2026-11-03_trial_v3_hmi_identity_failure/space.txt`
línea 15 EFS_RO: total 65024, usado 63973, libre 1050, uso 99%. Línea 7 hbdebug:
total 337264, libre 320586. Unidades interpretadas como KiB; conservar salida original.
Es evidencia histórica, no capacidad libre actual ni presupuesto autorizado a consumir.
