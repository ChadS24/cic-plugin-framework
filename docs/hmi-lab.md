# Dos aplicaciones BMW con XML independiente

> **Rama feature/native-hmi.** La [guía de entradas directas](rutas-hmi.md) describe la variante sin Apps. Las menciones a Apps corresponden al paquete estándar o a pruebas anteriores. En el laboratorio actual CFS inicia la carga en segundo plano y los plugins se gestionan desde Ajustes CFW.

Resultado de IDEmu CIC HIGH, 13 de diciembre de 2026. **Dos aplicaciones registradas por el gestor BMW al arrancar convivieron en CD/Multimedia**. Una leyó un XML fuera del directorio de plugins. No hubo que fusionar los controles en CFW.xml. Todavía hace falta probar el registro desde CFW después de arrancar HmiMain.

## Reproducir el experimento

Usar una copia desechable del emulador con REMOTE_HMI activo. La prueba necesita el toolchain de [compilación SH4](hmi-validation.md). Desde la raíz:

```powershell
python tests/host/test_hmi_lab.py
python tools/build_hmi_lab.py
```

El [generador](../tools/build_hmi_lab.py) crea tres ZIP en `out/hmi-lab/`. Cada uno contiene `sha256.json` y un árbol lógico `rootfs`. No son instaladores USB. El build normal de CFW no los incluye. Los stubs de enlace, firmware y capturas no se distribuyen.

| Archivo | XML HLA | XML HLB | Validación |
|---|---|---|---|
| control.zip | Junto a la biblioteca | Junto a la biblioteca | Estructura, ELF y hashes |
| mixed.zip | Junto a la biblioteca | Ruta externa | Estructura, ELF, hashes e interacción IDEmu |
| hdd.zip | Ruta externa | Ruta externa | Estructura, ELF y hashes |

1. Elegir un solo ZIP por arranque limpio. En IDEmu, copiar el contenido de `rootfs/usr/Hmi/data/ro/Plugins/` bajo `userfiles/Hmi/data/ro/Plugins/` de la copia de prueba. Verificar que no existan carpetas HLA o HLB previas. En el guest esas carpetas quedan visibles en `/usr/Hmi/data/ro/Plugins/`. Usar nombres de directorio cortos.
2. Proporcionar los XML externos indicados por el manifiesto **antes** del arranque del gestor. En la prueba mixta el único XML de HLB se preparó en RAM, en `/tmp/hlb.xml`, con un alias de QNX desde `/mnt/hbdebug/cicfw/hmi-lab/HLB/hmi.xml`. No había HLB.xml junto a la biblioteca. Comprobar la resolución del alias y la presencia de ambas bibliotecas con `pidin -p HmiMain mem`. Sin HDD ni alias, usar primero control.zip.
3. En CD/Multimedia abrir HLA, pulsar Probar HLA y volver a la lista. Abrir HLB, pulsar Probar HLB, luego Restablecer. Volver a HLA sin pulsar ningún botón adicional. Esperar a que termine cada transición de foco antes del siguiente paso.

## Resultado observado

| Paso | Evidencia |
|---|---|
| Inicio de QNX | Alias preparado, coding virtual activo. HmiMain cargó HLA.so y HLB.so en direcciones distintas |
| CD/Multimedia | Entradas HLA y HLB visibles simultáneamente |
| Primera instancia | Texto estático HLA XML. La acción 113 dio HLA OK |
| Segunda instancia | Texto estático HLB XML. La acción 113 dio HLB OK y la 114 dio HLB RESET |
| Vuelta a HLA | Seguía mostrando HLA OK |

Ambas descripciones usan estado 10, modelo 102 y acciones 113 y 114. La [fábrica](../examples/hmi-lab/probe.cpp) enlaza cada delegado al objeto entregado a esa instancia. El texto estático acredita la descripción leída. La respuesta al botón acredita la ejecución del handler. El estado diferente al volver comprueba que la segunda acción no sobrescribió el modelo de la primera.

## Qué queda por hacer

- Los dos manifiestos y bibliotecas se descubrieron **al arrancar**. El gestor suministró dispatcher, dependencias y parámetros a cada fábrica. La prueba no reutiliza el conector de CFW ni llama al alta desde `runtime.so`.
- Ambas bibliotecas son plugins BMW de laboratorio con `pluginAppInfo`. Un módulo CFW con `cicfw_module_query` no se convierte en plugin BMW añadiendo un XML. Falta diseñar el puente de callbacks y resolver el ciclo de vida por instancia.
- El alias confirma que se acepta una ruta absoluta externa. No mide la disponibilidad de un HDD durante el arranque en frío, la persistencia ni el comportamiento ante recursos ausentes.
- Siguiente prueba discriminante en emulación: observar el alta y la baja de una aplicación después del inicio, conservando Apps y su foco. Si el gestor solo enumera manifiestos al inicio, evaluar una reserva de instancias y medir qué ocurre cuando falta el XML. Evitar sustituir descripciones de instancias vivas sin comprobar antes la recarga.
- No se ha probado en vehículo. El [estado 30 de CFW](hmi-native.md) continúa siendo una prueba distinta.
