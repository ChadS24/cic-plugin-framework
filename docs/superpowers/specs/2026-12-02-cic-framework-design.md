# Diseño del framework CIC

Fecha: 2026-12-02. Estado: propuesta documentada para revisión; implementación pendiente.

## Intención y requisitos

Crear un repositorio independiente, inspirado en el SDK NBT EVO, con la ABI CIC ya
utilizada por Android Auto. Una aplicación inicial de relojes/diagnóstico motivará el
framework, pero no formará parte de su cargador. Funcionamiento totalmente autónomo.
El usuario confirma que existe un servidor diagnóstico probado; este diseño lo trata
como infraestructura existente. No equipara esa afirmación a cobertura de todas las ECU.

La flash EFS_RO estaba al 99% en las capturas iniciales: 1050 unidades libres sobre
65024. No hay medida actual. El diseño evita crecimiento de flash al añadir apps.

## Enfoques

1. Un plugin completo por aplicación en flash: sencillo pero repite integración y
   consume el recurso limitado. Descartado por el requisito del usuario.
2. Solo manifiesto en flash, biblioteca y XML en HDD: menor ocupación, pero el
   arranque depende del HDD y no ofrece una pantalla local de recuperación.
3. **Cargador fijo y pantalla mínima en flash, runtime y módulos en HDD:** propuesta
   recomendada. La disponibilidad del HDD no impide construir la aplicación base.
   Cuesta algunos KiB más, pero permite informar de un runtime ausente o incompatible.

El usuario ha solicitado el framework con módulos HDD; el detalle de la opción 3 es
una decisión propuesta por el diseño, no una opción de recuperación ya probada.

## Partes y responsabilidades

```text
HmiMain
  -> CFW.manifest + CFW.xml + CFW.so                 FLASH
       -> releases/<version>/libcicfw.so         HDD, dentro de HmiMain
            -> adaptador CIC + catálogo + UI
            -> apps/<id>/<version>/module.so     HDD, dentro de HmiMain
            -> IPC -> servicios independientes  HDD, otros procesos
                       -> diagnóstico C++ -> servidor CIC existente
```

El directorio corto `CFW` evita repetir los problemas históricos del escáner CIC con
nombres largos. `CFW.so` exporta `pluginAppInfo`, construye una `bmw::PluginApp` nativa,
registra trampolines para todos los IDs reservados (ver "Trampolines"); el de «Abrir aplicaciones» carga el runtime por ruta
absoluta desde HDD y le entrega un contexto prestado. Siempre
devuelve la app nativa si pudo construirla, aunque falle el runtime. El XML fijo
contiene el acceso y una pantalla inicial con texto de indisponibilidad por defecto.
El XML incluye un botón de apertura. El runtime sustituye el estado tras abrirse.
No actualiza modelos desde la factory antes de que arranque el adaptador HMI.

El bootstrap utiliza constructor/destructor nativos, addHandler/Delegate, updateModel
para estado y errores, y el enlace del runtime. El handler de apertura es del bootstrap. La localización del texto básico, si precisa lógica adicional, se pospone;
no se importa el sistema completo de traducciones de Android Auto.

El runtime implementa toda la lógica ampliable: validación de módulos, selección,
despacho de eventos, actualización de modelos, servicios y perfiles CIC. Las apps
no acceden a direcciones HMI ni a clases BMW. El diagnóstico no vive en HmiMain.

## Menús y controles

V1 propone un XML fijo compacto con tres estados: lista de aplicaciones, lista de
elementos de una app y detalle/estado. Sus modelos se rellenan dinámicamente desde
HDD; identificadores nativos reservados al host, claves lógicas por app. Esto permite
añadir aplicaciones que usen esas plantillas sin tocar flash ni reiniciar HmiMain,
si la actualización de listas se valida en CIC.

**Puerta técnica:** la API DataTable/list y su ABI deben verificarse primero en CIC.
El SDK ARM es una referencia, no prueba de compatibilidad. Si esta puerta falla,
no se entrega un framework supuestamente dinámico: se revisa el diseño antes de
implementar el catálogo. No se amplía silenciosamente el XML de flash por cada app.

### XML genérico reservado (sin XML por app)

`PluginApp::start` lee DescFile durante el bucle de arranque de HmiMain
(LIBAPPFRAMEWORK_ANALISIS §8.1), antes de que hbdebug esté garantizado montado:
el XML vive siempre en flash. Para no añadir un XML por app, `CFW.xml` declara un
conjunto fijo de elementos reservados que el runtime asigna a módulos:

| Reservado | Uso | Consumidor previsto |
|---|---|---|
| estado lista apps + lista elementos + detalle | plantillas SDK | apps SDK (Tarea 2) |
| N `raAction` + N `raDataModel` | botones y textos con modelo | SDK y nativos |
| 1 `terminalUI` con `property 26` | vídeo/teclas a pantalla completa | nativo (p. ej. AA) |
| 14 `raDataRequestModel` (230-243): `vehicle.*` location/speed/parkingbrake/speedlock/acceleration/mileage_in_km/tankrange/vin, `mmi.*` language/units/timezone, DateTime, `office.*` messagescount/tts | datos del vehículo y HMI | runtime, nativos y servicios |
| `actionEvent` -> `hmiAction` | navegación desde código (`triggerEvent`) | runtime |

El texto `text=` de botones es fijo; lo dinámico va en listas o etiquetas con modelo.
Una app nativa no obtiene entrada propia en el menú principal: se abre desde la lista
de "Apps" y navega a los estados reservados. N y los IDs exactos se fijan en Tarea 2
con medida de bytes; coste previsto 1-2 KiB dentro del presupuesto de flash.
Ampliar el conjunto reservado exige nueva versión del paquete de flash, no por app.`nLos tipos de datos son todos los encontrados (XML BMW extraído + strings de HmiMain);`nacceleration, mileage_in_km, tankrange y vin solo aparecen en el binario. Si un tipo`ndesconocido hace que HmiMain rechace CFW.xml, retirarlo (prueba de coche Tarea 1).

### Trampolines de handlers en el bootstrap

`addHandler` solo inserta en un mapa de `PluginApp` (+72) y `invokeCommand` lo busca
en cada despacho (análisis estático), así que un registro tardío probablemente
funciona, pero no hay prueba en coche y registrar desde dentro de un handler del
mismo mapa podría reubicarlo durante el despacho. Por eso el bootstrap registra en
la factory un trampolín para **cada** ID reservado de `CFW.xml`: acciones
(`addHandler`), eventos de componente (`addHandler(comp, ev)`, si existe en el
perfil) y data updates (`addDataUpdateHandler`, resuelto por dlsym, opcional).
Cada trampolín reenvía `(tipo, id, Parcel prestado)` al runtime si está en ATTACHED
y devuelve false sin efecto en otro caso. El runtime nunca llama a addHandler; los
IDs reservados son la única superficie de eventos. Coste previsto: cientos de bytes.

La creación arbitraria de estados/controles nativos, cargar XML adicionales en vivo
y reutilizar el remoting A4A son investigación posterior, no requisitos de V1.
Un SDK de dibujo para relojes personalizados es una extensión posterior en HDD;
no se incluye un renderizador ni se promete funcionalidad de gauges en la V1.

### Proyecto posterior: gfx LVGL (overlay por layermanager)

Gráficos propios a pantalla completa con LVGL (MIT, C) en un **proceso aparte** en
HDD, `cicfw-gfx`, dibujando por encima del HMI mediante el cliente del layermanager.
Un fallo del proceso no derriba HmiMain. No forma parte de V1.

Actualización 2026-12-02: el usuario autoriza adelantar una demo autónoma de LVGL
en HDD antes de las puertas de coche del framework. Implementación local en
`src/gfx/`, LVGL 8.3.11 fijado por commit y SHA256, adaptador GF privado y launcher
manual de recuperación. No cambia el contrato V1 ni declara superadas las pruebas
de vehículo; [detalles y límites](../../gfx-lvgl.md).

Base ya probada en coche (cic-aa-plugin, aapsplash del instalador, PR #34, 2b79e8e):
`lmgrComponentConnect` -> `lmgrRegisterDisplayable(cid 300, w, h)` -> `lmgrGetVfb`
(VFB doble buffer: pintar todas las superficies, si no hay franjas/parpadeo) ->
`lmgrUpdateVfb` -> `lmgrShowDisplayables({300})`; al terminar restaurar `{256}`.
Sin parpadeo confirmado. Descartado: `gf_layer_attach` exclusivo en capas 3-7
(GF_ERR_IODISPLAY, las posee layermanager). Referencia externa coherente: IDEmu
issue #5 (mismas llamadas lmgr*, LVGL en QNX 6.3 SH-4A, solo emulador; licencia
PolyForm Noncommercial: no copiar código).

```text
CFW (flash) -- trampolines / terminalUI reservado -- teclas iDrive
  runtime (HDD) -- app nativa "Gráficos": spawn + memoria compartida
    cicfw-gfx (proceso HDD) -- LVGL -- lmgr* -- pantalla
```

- Entrada: la app abre el terminalUI reservado (captura teclas, como AA) y el runtime
  reenvía teclas por memoria compartida; LVGL las consume como indev **encoder**
  (giro, pulsación) + teclas dirección/BACK.
- Salida: BACK/MENU, pérdida de foco o fin del proceso -> `ShowDisplayables({256})`
  y `UnregisterDisplayable`; el runtime vigila el proceso y restaura si muere.
- Riesgos abiertos: HMI reafirmando cid 256 con uso normal (AA reafirma cada
  500 ms); fps/CPU de LVGL a 1280x480 en SH4; LVGL v9 exige C99 (gcc 3.3.5 con
  gnu99, si no v8.3); orden de píxel del VFB (IDEmu indica A,B,G,R: verificar).

## Límites de ABI

Dos contratos diferentes: ABI privada BMW/CIC (bootstrap/adaptador) y ABI C propia
(bootstrap-runtime y runtime-app). Ambos contratos propios tienen versión mayor,
tamaño de estructura y capacidades. Las versiones mayores desconocidas se rechazan
antes de invocar callbacks. No se exponen detalles de layout de BMW a las apps.
Ver documentos de ABI y contratos para propiedad y ciclo de vida.

### Niveles de módulo y modelo de confianza

Runtime y módulos se cargan con dlopen dentro de HmiMain: mismo proceso, permisos
y memoria que el HMI. No hay aislamiento; cualquier módulo cargado puede técnicamente
llamar símbolos o direcciones privadas, igual que Android Auto. Un fallo derriba
HmiMain. La política limita lo que el framework soporta, no lo que el código puede hacer:

1. **SDK** (por defecto): solo `CicFwHostV1`. Sin tipos BMW ni perfil de firmware;
   portable entre variantes CIC soportadas por el runtime.
2. **Nativo** (confianza): declara `CICFW_CAP_NATIVE` y un perfil HmiMain exacto.
   El runtime solo lo carga si el perfil detectado coincide; si no, aparece como
   no disponible sin invocar callbacks. Puede usar ABI privada (hooks, vídeo, teclas,
   datos de vehículo) bajo su propia responsabilidad: comprobación de firmas antes de
   cada parche, restauración en close/destroy y ejecución en el hilo correcto.

Solo módulos propios revisados en ambos niveles; no se cargan módulos de terceros.
Lo que varios módulos nativos repitan se promueve a capacidad del SDK con sus
comprobaciones de perfil centralizadas en el adaptador. V1 implementa solo el nivel SDK;
el nivel nativo se diseña tras las puertas de Tarea 2.

## Ciclo de vida y fallos

1. HMI crea la app nativa y registra el handler de apertura. No lee HDD ni carga
   runtime en la factory. Devuelve la app nativa sin updateModel prematuro, igual
   que create del plugin funcional antes de que su onConnect cargue libcicaa.
2. Al pulsar «Abrir aplicaciones», lee active y carga el runtime con dlopen modo 2,
   como el plugin. Valida descriptor y ejecuta attach. La lectura y dlopen son E/S
   síncrona en el handler: medir latencia y revisar carga asíncrona si perjudica la
   navegación. Se evita el coste en arranque, no se garantiza una carga sin bloqueo.
   attach prepara y valida todo antes de registrar handlers. El primer registro es
   el punto de compromiso: después no puede devolver fallo ni liberar su contexto;
   cualquier fallo posterior se representa como estado degradado con callbacks válidos.
   No se presupone una API CIC para retirar handlers. Incluso un runtime rechazado
   después de dlopen queda cargado hasta terminar el proceso; query y constructores
   no pueden registrar tareas ni handlers.
3. Tras attach correcto se invoca open del runtime explícitamente: no se depende
   de otro evento de foco que quizá ya ocurrió. El escaneo y los procesos se preparan
   fuera del hilo UI y sus resultados usan dispatch CIC validado, no post de NBT.
4. Descubrir un módulo lee metadatos; no hace dlopen de todas las apps. Abrir una
   app valida y carga su ELF. Los constructores ELF también deben ser triviales.
5. Cambiar de app cierra su vista y suscripciones. No hace dlclose. Las bibliotecas
   quedan fijadas hasta el reinicio de HmiMain para evitar referencias colgantes.
6. La destrucción detiene el reenvío, invalida tokens de tareas y suscripciones,
   ejecuta shutdown del runtime y finalmente usa el destructor nativo. No se descarga
   código en la secuencia de cierre; las tareas diferidas deben detectar el cierre
   sin acceder a la app destruida. Estado de guardia vive hasta terminar el proceso.

Fallo al abrir: estado legible desde bootstrap. Ausencia de archivo o dlopen fallido
permite reintento con otra pulsación tras restaurar HDD. Un ELF cargado incompatible
se mantiene fijado y exige reinicio: no acumular cargas ni sustituirlo en sesión. Runtime y módulos no
se actualizan en memoria: una nueva versión de módulo ya cargado requiere reinicio.
Las apps nuevas pueden descubrirse con una acción de refresco.

Un fallo de un módulo UI puede derribar HmiMain: dlopen no es aislamiento. La V1
admite módulos propios de confianza. Servicios intensivos o susceptibles de bloqueo
van en otros procesos, con IPC acotado y estados explícitos de indisponibilidad.

## Almacenamiento y actualización

Objetivo total flash: <= 16 KiB de archivos stripped, más medida de bloques reales.
Si se supera, revisar símbolos, dependencias y separación antes de desplegar.
No es una garantía de que un CIC concreto tenga ese espacio disponible.
Cada nueva aplicación aporta cero archivos a EFS_RO.

HDD raíz `/mnt/hbdebug/cicfw`. Un archivo `active` contiene un identificador de release
validado (sin barras ni puntos de traversal); bootstrap compone una ruta absoluta.
No se depende de symlinks. Las versiones se publican en directorios nuevos y se
activa `active` con rename dentro del mismo filesystem. Se conserva la anterior.
Durante una sesión no se sobrescribe ningún ELF cargado. Ver despliegue.

## Alcance y orden

V1 entrega bootstrap mínimo, runtime, plantillas, catálogo HDD y app ejemplo de
estado. No entrega intérprete EDIABAS, control de centralitas, motor AA, hot unload,
tienda, scripting, networking externo ni compatibilidad universal CIC.

Primero demostrar presupuesto/arranque y listas nativas con nuestra ABI; después
congelar contratos V1 e implementar catálogo y ejemplo. EDIABAS es un consumidor
posterior del framework y se planificará por separado.

## Criterios de aceptación

- Construcción SH4 con herramientas existentes y descriptor CIC comprobado.
- Paquete de flash medido y dentro de presupuesto; instalación condicionada al
  espacio real observado, incluyendo margen para operaciones del filesystem.
- Runtime ausente/incompatible no impide navegar por el HMI original.
- Una app ejemplo se añade solo por HDD y aparece al refrescar.
- Abrir, cerrar, salir con MENU y volver no deja callbacks sobre objetos destruidos.
- Un servicio caído marca los datos como no disponibles; no congela HmiMain.
- Rollback HDD restaura la versión anterior tras reiniciar sin reescribir flash.

Las pruebas host/build y las pruebas de coche se registran por separado.
