# Instalaciones desde Ajustes y accesos BMW por plugin

Variante experimental de [HMI nativo](hmi-native.md) para una copia desechable de IDEmu. El instalador normal y la ABI pública de CFW 0.8.5 conservan su comportamiento. El paquete de laboratorio sustituye el bootstrap CFW de la imagen de prueba. No lo mezcles con otra versión de CFW ni lo copies al vehículo.

## Navegación prevista

| Entrada | Tipo BMW | Lista BMW | Qué hace al recibir el foco |
|---|---|---|---|
| Demo exec | Multimedia | 27003 | Ofrece Abrir Demo exec. El proceso escribe /tmp/cfw-exec-demo.ok al ejecutarse |
| Ajustes CFW | Settings | 21006 | Instalar y gestionar apps. Muestra también el reinicio cuando hay cambios pendientes |
| Demo native | VehicleInformation | 23004 | Busca native-demo por ID y abre su página nativa |

Cada plugin queda directamente en la raíz de su sección BMW. No se genera el contenedor Apps. El menú principal del CIC conserva sus categorías originales. Para una imagen previa retira el antiguo manifiesto de CFW de la copia de laboratorio antes de arrancar o usa una imagen limpia. Superponer el ZIP puede dejar Apps y un segundo runtime activos.

Dentro de Ajustes CFW, elige **Instalar y gestionar apps**. Las nuevas del USB llevan +, las instaladas con otra versión disponible llevan un punto. Una nueva inicia la instalación al seleccionarla. Una instalada abre opciones con Abrir, actualizar si procede, borrar y volver. Borrar ejecuta la operación al pulsar la fila. El botón Volver de la lista de gestión vuelve a la raíz de Ajustes CFW. Reiniciar pide una segunda selección. Abrir permite utilizar también una instalación nueva antes de generar su acceso o si BMW deshabilita su destino.

El catálogo sigue usando `apps` en el HDD y `plugins` en usb0 o usb1. `pkg.sh` ejecuta la operación fuera del hilo HMI. El runtime conserva el bloqueo de paquetes y consulta el resultado. Busca `route focus`, `settings install`, `settings remove` y `poll` en los logs de CFW. Un mensaje de solicitud por sí solo no acredita una copia correcta. Contrasta `pkg.status`, los archivos y la versión redescubierta en HDD.

## Elegir una ubicación

Añade `menu` dentro de `[plugin]` en el descriptor que recibe [el generador](../tools/build_routes_lab.py). Ejemplo completo en [plugin.ini de prueba](../examples/hmi-lab/routes/plugin.ini).

```ini
[plugin]
id=native-demo
name=Demo native
version=1.1.0
type=native
lib=native_demo.so
min_framework=2
menu=VehicleInformation
```

Sin `menu`, o con `menu=Apps`, el plugin aparece directamente en Multimedia. Se admiten destinos en `Multimedia`, `VehicleInformation`, `Settings`, `Navigation`, `Radio`, `Phone`, `OnlineServices` y `Addressbook`. Consulta las [reglas de BMW y sus iconos](componentes-cic.md). El gráfico de entrada depende de la regla del menú. El generador rechaza destinos desconocidos e IDs duplicados.

La elección se materializa **al generar la imagen de laboratorio**. El gestor BMW enumera los manifiestos al arrancar. Instalar desde USB actualiza el catálogo de Ajustes CFW. Crear, mover o eliminar el acceso BMW requiere regenerar el conjunto y arrancar en una imagen limpia sin alias antiguos. Un acceso que pierde su plugin muestra un aviso. No se asigna al siguiente elemento de la lista. Para un ejecutable hay que seleccionar Abrir explícitamente, para evitar que recuperar el foco cree un proceso.

## Construcción y comprobación

Con el toolchain de [validación SH4](hmi-validation.md), desde la raíz del framework

```powershell
python tools/build_routes_lab.py
python tools/build_routes_lab.py --control
python tests/host/test_routes_lab.py
python tools/run_host_tests.py
```

Los dos primeros comandos generan `out/hmi-lab/routes.zip` y `routes-control.zip`. Sin argumentos incluyen dos ejemplos SH4 con sus descriptores, un módulo native y un programa exec. El control cambia los destinos a Multimedia para ejercitar la misma lógica cuando el emulador bloquea los menús. Los ZIP llevan `routes.json` con nombre BMW, destino, título e ID, y `sha256.json` con el hash de cada fichero de rootfs.

Para preparar otras entradas pasa los ficheros como argumentos, por ejemplo `python tools/build_routes_lab.py ruta/uno/plugin.ini ruta/dos/plugin.ini`. Este modo reemplaza el ZIP de laboratorio y presupone los plugins instalados por separado. Los tests del ZIP usan el conjunto de demostración.

1. Prepara una copia limpia de IDEmu con REMOTE_HMI activo, siguiendo el [laboratorio](hmi-lab.md). Usa solo un ZIP por arranque.
2. Mapea `rootfs/usr/Hmi/data/ro/Plugins` en `userfiles/Hmi/data/ro/Plugins` y el árbol `rootfs/mnt/hbdebug/cicfw` en el HDD de prueba. Para navegación también sirve un alias de QNX a una copia del árbol en EFS_RO. Un árbol de solo lectura impide validar instalaciones y logs persistentes.
3. Comprueba con `pidin -p HmiMain mem` las bibliotecas CFS, R00, R01 y una sola routes.so. Espera al arranque y verifica por separado cada entrada, su foco y la respuesta a pulsaciones.
4. En una imagen con HDD de escritura y USB de prueba, comprueba instalación, actualización, borrado y nueva enumeración. No confundas poder ver la fila con haber completado una escritura.

## Cómo se comparte el runtime

Cada bootstrap tiene un contexto privado `CfRoute` y el mismo contrato de modelos, acciones y estados de CFW.xml. Solo CFS (Ajustes CFW) programa el arranque en segundo plano al crear su instancia BMW, incluso sin entrar en Ajustes. La opción autostart=1 sigue siendo exclusiva de los plugins native. No se cambia desde el menú. Los tres cargan `routes.so` del HDD. El primer attach inicializa el catálogo y el entorno de módulos. Los siguientes comparten ese estado. Al cambiar el foco, `cf_hmi_bind` dirige los modelos al objeto BMW activo y se restauran sus capacidades. El dispatcher ignora las acciones de las otras instancias. El último cierre libera los módulos. Esta ruta está aislada por `CF_ROUTE_LAB`.

La navegación comparte una sola página activa. El ID del plugin se resuelve en cada apertura y se verifica la versión mínima del framework. No se registra una aplicación en caliente ni se cambian los objetos BMW públicos del SDK. Quedan por validar el cambio de foco durante una operación de paquete, el retorno desde pantalla completa y el cierre con callbacks pendientes.

## Resultado del laboratorio

En el [registro de validación](validation.md) se distingue el perfil de destino del perfil de control. En esta imagen los menús principales Ajustes e Info vehículo quedaron deshabilitados. En el control anterior con Apps, desde Multimedia se comprobó la lista de gestión, el aviso de USB ausente, las opciones de la demo instalada, el cambio de aplicación y una acción del módulo abierto directamente. Las escrituras del gestor de paquetes se probaron en host.

En la versión sin Apps, el control Multimedia mostró las dos demos directamente. Tras pulsar Abrir en la de tipo exec se verificó el fichero de ejecución dentro de QNX. Al cambiar a Demo native apareció la página del contador sin pasar por otro lanzador. Para repetir la comprobación usa una imagen nueva y confirma que falta el fichero de prueba antes de abrir el ejecutable.
