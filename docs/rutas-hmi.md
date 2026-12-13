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

## Pasar de un plugin a su entrada BMW

Para generar el mismo conjunto sin incluir los binarios de ejemplo ejecuta desde la raíz del repositorio

```powershell
python tools/build_routes_lab.py examples/hmi-lab/routes/plugin.ini examples/hmi-lab/routes/exec-demo/plugin.ini
```

El orden de argumentos determina los alias R00, R01 y siguientes. Conserva el orden si vas a comparar dos imágenes. Esta orden sustituye `routes.zip`. Para recuperar las demos empaquetadas ejecuta de nuevo el generador sin argumentos. Comprueba siempre `routes.json` antes de copiar una prueba.

| Campo | Quién lo utiliza | Efecto |
|---|---|---|
| `id` | Generador y catálogo | Clave estable de la carpeta, del acceso y del registro. De 1 a 31 letras minúsculas ASCII, dígitos o guiones |
| `name` | Generador y catálogo | Título de la entrada, hasta 31 bytes. Para cambiar el título BMW hay que regenerar el XML |
| `menu` | Generador | Determina `applicationType`. Se distingue entre mayúsculas y minúsculas |
| `type`, `lib`, `exec` | Runtime | El tipo de la versión activa elige entre cargar el módulo y ofrecer la ejecución del proceso |
| `min_framework` | Runtime | Impide abrir una versión que exige una ABI superior |
| `autostart` | Runtime | Opción del desarrollador para módulos native. Omitirla en exec. No altera el destino del menú |

El generador comprueba identidad, nombre y destino. La lectura completa del descriptor corresponde al [analizador de CFW](../src/runtime/plugin_ini.c). Una compilación correcta del acceso no acredita que el plugin esté instalado.

### Archivos que deben coincidir

En la imagen de ejemplo, `R00.manifest` apunta a `R00.so` y `R00.xml` en `/usr/Hmi/data/ro/Plugins/R00/`. El bootstrap conserva el ID `native-demo`. El [catálogo](../src/runtime/catalog.c) busca la versión activa en el HDD.

```text
/mnt/hbdebug/cicfw/
    routes.so
    pkg.sh
    apps/
        native-demo/
            active                    contiene 1.1.0
            1.1.0/
                plugin.ini
                native_demo.so
        exec-demo/
            active                    contiene 1
            1/
                plugin.ini
                demo
```

El nombre de carpeta tiene que coincidir con `id` y la versión de `active` con `version`. El ejecutable debe tener permiso de ejecución. Si el catálogo descarta una instalación incoherente, el acceso conserva su ID. La actualización del mismo ID y el alta de un nuevo destino son operaciones distintas.

### Arranque y foco

El [bootstrap](../src/bootstrap/bootstrap.cpp) de CFS espera 10 segundos para solicitar la carga en el hilo HMI mediante `PluginApp::post`. Si el cargador sigue vacío y el runtime no está disponible, programa hasta 36 reintentos separados por 5 segundos. Abrir una entrada también puede iniciar la carga antes. El primer attach prepara el entorno compartido y la notificación de capacidades activa el inicio de módulos. El mecanismo de recuperación de autoarranque se describe en [plugins](plugins.md).

El [runtime](../src/runtime/runtime.c) elige el destino al recibir el foco. El estado 10 y la acción de lista 111 se reutilizan dentro de cada instancia. `cf_hmi_bind` y `cf_mod_bind_app` actualizan el receptor de los modelos y el objeto de los módulos. El [menú](../src/runtime/menu.c) resuelve el ID sobre el catálogo actual. El proceso exec se solicita al pulsar Abrir y se comprueba si ya está en marcha. El mensaje de solicitud confirma el lanzamiento del shell. Para confirmar que el programa llegó a ejecutarse hay que comprobar una salida propia del proceso.

## Prueba de aceptación y diagnóstico

Usa el perfil de control en una imagen limpia. Desde la consola del emulador comprueba antes de abrir cualquier entrada

```sh
pidin -p HmiMain mem | grep -E "CFW|CFS|R00|R01|routes"
ls -l /mnt/hbdebug/cicfw/apps/exec-demo/1
ls /tmp/cfw-exec-demo.ok
```

1. Espera al arranque. Deben aparecer CFS, R00, R01 y una sola routes.so. El fichero de confirmación de la demo debe estar ausente.
2. En CD/Multimedia localiza Ajustes CFW, Demo native y Demo exec. Abre Demo exec. Si el foco está en la etiqueta inferior, sube una posición hasta Abrir Demo exec.
3. Pulsa Abrir y ejecuta `cat /tmp/cfw-exec-demo.ok`. El resultado esperado es `Demo exec OK`. Este fichero pertenece exclusivamente al [ejemplo](../examples/hmi-lab/routes/exec-demo/demo.c).
4. Vuelve a la columna izquierda y elige Demo native. El contador y las acciones deben aparecer directamente. Entra en Ajustes CFW para revisar las instalaciones. Comprueba el nombre de la fila antes de pulsar, especialmente en imágenes anteriores donde Borrar podía ocupar el primer puesto.

| Síntoma | Qué comprobar |
|---|---|
| Aparece Apps | Imagen anterior o manifiesto de CFW conservado. Repetir con una copia limpia |
| Ajustes y las demos aparecen juntos | Consultar `routes.json`. El perfil de control los reúne en Multimedia |
| Ajustes o Info vehículo están en gris | Probar el control y registrar por separado la disponibilidad del menú original |
| Runtime no disponible | Verificar el montaje, la ruta de `routes.so` y las bibliotecas mapeadas. El paquete USB normal usa `runtime.so` |
| La app no figura en gestión | Revisar carpeta, `active`, nombre de versión, descriptor y permisos |
| Se ve Lanzamiento solicitado sin efecto | Revisar el ejecutable, sus dependencias, el log del plugin y el efecto observable del proceso |
| El USB no aparece | Revisar `plugins` en usb0 o usb1 y el formato de cada descriptor. Una versión diferente puede ser anterior a la instalada |

Para volver al estado inicial, apaga la copia de prueba y restaura la instantánea limpia completa. Evita mezclar los manifiestos de una compilación con bibliotecas o descripciones de otra. Conserva los recibos y los resultados de la [matriz de validación](validation.md).
