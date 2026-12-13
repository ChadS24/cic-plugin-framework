# Validación y operación de CFW 0.8.5

## Qué se ha comprobado

| Evidencia | Alcance |
|---|---|
| Análisis del CIC HIGH | Símbolos y referencias del firmware descritos en [recursos](abi/hmi-plugin-resources.md) |
| `test_modules` en host | Con y sin capacidad, entrada desde fila 4, tres pistas y Volver, acción de siguiente, pausa, opción y recuperación del menú con foco simulado |
| Build QNX SH4 | Comprobaciones de ELF, presupuesto y enlaces de modelos, botones y navegación XML de [build.py](../tools/build.py) |
| SDK exportado | Proyecto independiente generado, comprobado, compilado y empaquetado. Validación de hashes del plugin y presencia de `hmi_page` en el header exportado |
| CIC y emulador | Falta cargar esta página en HmiMain real, comprobar maquetación, interacción y retorno. Las pruebas anteriores de Apps y LVGL no cubren el estado 30 |

El host simula la función de página. No ejecuta el adaptador BMW, la resolución de símbolos en QNX ni el parser de HmiMain. El XML puede superar el build y fallar al integrarse en el coche.

## Reproducción desde el checkout

Usar Python 3.10+, GCC de host y toolchain SH4 de QNX 6.3 con `QNX_HOST` y `QNX_TARGET`. Ver [SDK](sdk/agent-sdk.md) y [LVGL](sdk/lvgl.md). Ejecutar desde la raíz y detenerse ante cualquier error.

```powershell
python tools/build_ui.py --host
python tools/build.py
python tools/run_host_tests.py
$destino = Join-Path (Split-Path (Get-Location) -Parent) ("sdk-hmi-" + [guid]::NewGuid())
python tools/validate_agent_sdk.py --sdk-zip out/CFW-sdk.zip --output $destino
Get-Content out/receipt.txt
Get-FileHash out/CFW-0.8.5-usb.zip -Algorithm SHA256
```

Si faltan `libcicfw-ui.dll.a` o `libcicfw-lvgl8.dll.a` en Windows, comprobar que el primer paso generó la plataforma Windows y repetir el build y las pruebas. No sustituir bibliotecas a mano. Los ZIP son salidas locales ignoradas por Git. El SDK es para desarrollo y el ZIP USB para instalación.

### Recibo local de referencia de 1512d58

| Archivo | Bytes |
|---|---:|
| CFW.manifest | 522 |
| CFW.so | 7 984 |
| CFW.xml | 3 290 |
| Total en flash | 11 796 de 16 384 |
| runtime.so en HDD | 29 812 |
| native_demo.so en USB | 3 536 |

El margen de build es 4 588 bytes. El espacio libre real del CIC y el necesario para temporales se comprueban aparte. Usar el recibo del build concreto para hashes y tamaños. Los formatos de fin de línea pueden cambiar los tamaños.

## Instalación y reinicios

1. Conservar el paquete completo anterior y archivar los logs que ya estén en el USB. Revisar [requisitos de integración](deployment.md) y el [instalador](../packaging/installer/copie_scr.plain.sh). El cambio desde 0.8.4 afecta a flash y HDD. Actualizar solo el runtime no aporta el estado 30.
2. Para instalar, extraer el ZIP USB en la raíz FAT32. Verificar `copie_scr.sh`, `CFW/` y `plugins/native-demo/plugin.ini` versión 1.1.0. Comprobar que no hay marcadores de exportación o desinstalación de otra sesión.
3. Insertar el USB con el CIC ya arrancado. El instalador usa `/fs/usb0` y deja el informe `CFWINSTALL.TXT` en la raíz. El instalador exporta logs previos, actualiza el HDD y compara los tres archivos de flash. Si hay una instalación anterior y cambia la flash, intenta guardar una copia verificada en `CFWBACKUP/<n>/` o reutilizar una idéntica. Esta copia no cubre el runtime del HDD.
4. Si hubo cambios, `INSTALLED_REBOOTING` anuncia **reinicio automático del CIC**. `UP_TO_DATE_NO_REBOOT` indica que no se solicita reinicio. Esperar el final de la instalación antes de iniciar la prueba.
5. En Apps → Gestionar instalar o actualizar Demo native. La presencia del plugin en el USB no demuestra su activación. Comprobar la versión activa en el catálogo o en `apps/native-demo/active`. Si se había cargado otra versión en el mismo proceso, atender el aviso de reinicio pendiente. La carga de un módulo ya mapeado no se sustituye en caliente.

## Una sesión de prueba

Realizar con el coche estacionado. Registrar versión, hora de inicio y resultado de cada paso. Fotografiar la pantalla al entrar y después de cambiar la pista.

| Paso | Operación | Resultado esperado |
|---|---|---|
| 1 | Apps → Demo native → Probar HMI BMW | Título Demo HMI, Pista 1, Reproducir, Repetir, tres herramientas y lista |
| 2 | Seleccionar Pista 3 desde la lista | Etiqueta Pista 3 y registro de pista |
| 3 | Herramienta siguiente y anterior | 3 → 1 → 3, acciones 117 y 115 |
| 4 | Botón principal y herramienta central | Reproducir → Pausa → Reproducir, acciones 113 y 116 |
| 5 | Pulsar Repetir dos veces | Cambio visual y vuelta al valor inicial, dos acciones 114 |
| 6 | Usar Volver, reabrir y usar Back físico | Recuperar el menú de la demo en ambos casos. Comprobar que no se pierden entradas |
| 7 | Probar Pantalla completa y una tecla | Comprobar regreso desde terminalUI y contador de teclas. Volver a Apps y abrir otro módulo |

No esperar sonido. Anotar por separado iconos, textos, selección y respuesta real. La demo conserva pista, pausa y repetición mientras viva la instancia.

## Logs y diagnóstico

El [logger](../src/runtime/log.c) escribe bajo `/mnt/hbdebug/cicfw/logs/`. El runtime usa `framework.log` y la demo `native-demo/plugin.log`. `host->log` encola mensajes y `spawn_logged` conecta stdout y stderr del hijo al fichero del módulo. La cola de 64 entradas puede descartar mensajes si se llena. Las sesiones se acumulan.

Para recoger el resultado después de la prueba, usar el instalador con el fichero vacío `CFW/logs_only`. Esta ruta termina tras exportar, sin instalar ni reiniciar. Hacerlo antes de apagar el CIC. Archivar `CFWLOGS/` completo antes de otra exportación, que reutiliza los destinos. No publicar volcados con datos personales.

| Síntoma | Qué comprobar primero |
|---|---|
| Falta la fila | Versión 1.1.0, tamaño del host, puntero y capacidad 4. Revisar bootstrap, soporte de mapas y versión realmente cargada |
| `HMI unavailable` | Rechazo de `mod_page` o adaptador booleano. Este mensaje no distingue la causa |
| `native page` y `enter pending` sin pantalla | Se solicitó navegación. Verificar XML instalado, evento 32, foco y errores de integración BMW |
| `Pista N` sin cambio visual | El host aceptó la publicación. Contrastar el modelo 151 con la pantalla y buscar errores del HMI |
| No aparece `HMI action N` | Comprobar si la acción es 113–117. La lista usa 111 y registra la pista directamente |
| Se queda al volver | Anotar si se usó Volver o Back y buscar `visibility` y `return from module page` en el log del framework |
| Exportación incompleta | Revisar `LOG_COPY_FAIL` y `LOG_EXPORT_INCOMPLETE`. Conservar los ficheros originales y repetir la recogida |

## Fallo de actualización

Guardar el registro del instalador y la copia previa. Si aparece `EFS_FULL_NO_CHANGE`, `BACKUP_FAILED_NO_CHANGE` o `REMOUNT_RW_FAIL_NO_CHANGE`, verificar también la versión del HDD porque su instalación se ejecuta antes de la fase de flash. Con `PLUGIN_WRITE_FAILED` comprobar los tres ficheros como conjunto. Para regresar a una versión conocida usar su paquete completo verificado y conservar las aplicaciones y sus datos. No hay reversión automática conjunta de flash y HDD. Consultar [despliegue](deployment.md) antes de cualquier intervención de recuperación.
