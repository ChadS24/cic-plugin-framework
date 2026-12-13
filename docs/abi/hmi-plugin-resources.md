# XML por plugin en CIC HIGH

[Laboratorio de XML independientes en IDEmu](../hmi-lab.md). Dos instancias BMW verificadas al arranque. Alta en caliente pendiente.

Análisis estático del firmware local, 13 de diciembre de 2026. Análisis inicial previo al ensayo de carga descrito arriba.
Las direcciones corresponden a esta extracción SH4 little endian.

## Ruta local

- En lib/dll/libAppFramework.A.so el constructor bmw::PluginApp C1
  (VA relativa 0x9f74, 968 bytes) referencia pluginAppConnector, DescFile,
  TextDBFile e ImageDBFile. Los literales de 0xa1e8, 0xa21c, 0xa254 y
  0xa28c sumados a DT_PLTGOT 0x10858 apuntan a las cuatro claves.
- getResourceFile en 0xac5c distingue tres recursos (0, 1, 2). El constructor
  recibe dos Bundle. libCoreFramework.A.so exporta Bundle::operator[] mutable.
  Falta verificar tipos Variant, propiedad de objetos y ciclo de alta.
- HmiMain contiene CLocalPluginAppConnector, CLocalCommAdapter y los mensajes
  RegisterPluginApplicationRequest, AddResourceToPluginApplicationRequest,
  IsRegisteredPluginApplicationRequest y UnregisterPluginApplicationRequest.
  Sus diagnósticos distinguen descripción ausente y fallos de bases de textos
  e imágenes por instancia. Esto no prueba que el conector admita dos clientes.
- src/bootstrap/bootstrap.cpp cf_create recibe dispatcher, nombre, dependencias
  y parámetros del cargador BMW y devuelve una sola aplicación. El módulo HDD
  recibe servicios de CFW después de esa creación. Agregar un XML a su carpeta
  no modifica los parámetros de la instancia ya registrada.

## Ruta remota

HmiMain, offsets de fichero 0x10f9d6c y 0x10f9ebc. Los diagnósticos de
CRHMIApplication indican que setResource precede a initialize, se requiere una
descripción y se rechazan recursos nuevos después de inicializar. Aparecen
_desc.xml, _textdb.zip e _imagedb.zip. No asumir el mismo formato local.

## Prueba discriminante pendiente

En emulador con HMI y HDD montado, validar primero una instancia BMW de prueba
con DescFile en HDD y un título exclusivo. Comprobar lectura y acción de botón.
Después comprobar dos instancias con nombres distintos, aislamiento de acciones,
baja y reapertura sin perder Apps. Si solo se admite una, evaluar generar en
instalación un XML común a partir de fragmentos por plugin, con remapeo de IDs
y recuperación si falta HDD. Esa alternativa requiere recarga del HMI.

## Identidad del conector de CFW

El gestor principal ya entrega CLocalPluginAppConnector a CFW. Según el
desensamblado local_plugin_execution_vs_most.disasm.txt y la reconstrucción
PLUGIN_SYSTEM_RECONSTRUCTION.md, CSpecialAppsHelper (0x0828c940) lo construye
en 0x0828c99c, con ID 5 para PIM y 0 para el resto. El ID 0 solicita asignación
local automática (0x082a4874..0x082a4888). MOST en el manifiesto no identifica
un transporte remoto en esta ruta. Hay que distinguir la clase compartida de
una instancia concreta. Investigar un alta independiente por módulo antes de
intentar compartir el conector de la aplicación principal.

## Procedencia y alcance del análisis

Extracción local HIGH_ECE_USA. Se conservan las huellas SHA-256 para contrastar variantes sin redistribuir firmware. Las notas de desensamblado citadas arriba pertenecen al espacio de investigación externo al repositorio.

| Fichero | SHA-256 |
|---|---|
| `usr/Hmi/bin/HmiMain` | `DBEEF804385E0441190DDAA15BE84A99B068E82B6D3337FD287259A4CB1921AD` |
| `lib/dll/libAppFramework.A.so` | `2DB40CD2CDE171D9FB1DF78585C0FE363BCAE8DDDC80A05E2EA075CA0F879EA1` |

Las referencias del constructor son relativas a la biblioteca. Las direcciones del gestor son virtuales de HmiMain. Las cadenas de RHMI se citan por posición dentro del fichero. No mezclar estos tres sistemas ni trasladar offsets a otra versión.

### Evidencias que distinguen las rutas

| Punto de observación | Hallazgo | Pregunta abierta |
|---|---|---|
| `ManagedPluginApp` y gestor principal | Se solicita el conector antes de cargar la biblioteca. Hay diagnósticos separados para descriptor, conector y `pluginAppInfo` ausentes. El gestor usa `dlopen` para una biblioteca dinámica | ¿Hay una interfaz pública para pedir al gestor otra alta una vez arrancado? |
| `CLocalPluginAppConnector` | Constructor en 0x08e5b90c. El adaptador local gestiona la comunicación con HmiGen. El registro con ID cero contempla asignación automática | ¿Es independiente el ciclo de vida de cada adaptador y cómo se cancela un alta parcial? |
| `PluginApp::getResourceFile` | El selector 0, 1 o 2 devuelve referencias en +56, +60 o +64 en esta variante. Los nombres de las claves se ven en el constructor | Confirmar la asociación de cada selector a un recurso con una aplicación de prueba |
| `CLocalCommAdapter` | Diagnósticos de descripción ausente, peticiones de texto e imagen por instancia y errores de integración | Verificar rutas admitidas, formatos y orden de respuesta |
| `CRHMIApplication` y `CA4ARHMIAdapter` | La interfaz remota expone create, checkResource, setResource, initialize, setData, setProperty, setState y dispose. El firmware menciona caché por tamaño y hash | Los símbolos de transporte y serialización no establecen una API C local invocable desde el módulo |

La declaración MOST con ID 0 del [manifiesto CFW](../../packaging/flash/CFW.manifest) se interpreta en el contexto de ese gestor. El manifiesto de A4AApp indica biblioteca estática y su propio XML inicial. Esto no implica que CFW herede la sesión remota de BMW Apps.

### Componentes candidatos

| Recurso o control | Evidencia actual | Qué falta antes de ofrecerlo |
|---|---|---|
| `toolbarHmiState`, `button`, `radiobutton`, `separator`, `list`, `label` | Ejemplos PIM y [XML de CFW](../../packaging/flash/CFW.xml) | Prueba del conjunto en el CIC |
| `imageIdModel` | Referencias a iconos preinstalados | [Catálogo local y usos XML](../recursos-cic.md). Verificar aspecto con foco |
| `image`, `raImageModel` | Etiquetas y clase `CRemoteAppImageModel` | PNG de 160 × 160 y 40 × 40 en [IDEmu](../player-lab.md). Pendientes límites y destrucción |
| `gauge`, `raGaugeModel` | PIM define un modelo de tipo Date | Progress 0 a 100 con avance simulado en Sonora. Falta validar actualización periódica |
| `input`, `checkbox`, `chart`, `locationInput` | Vocabulario del parser | Averiguar esquema, modelos, propiedades y eventos por control |
| `popupHmiState`, `doubleHmiState`, `toolbarGauge` | Nombres presentes en HmiMain | Comprobar qué perfiles de descripción los admiten |
| `multimediaConnectionEvent`, `multimediaInfoEvent` | Eventos descritos por el firmware | Identificar proveedor y suscripción. Su presencia no implica audio ni integración de fuente |
| `setProperty`, `setPropertyWithMap`, `invalidateComponent` | Símbolos de PluginApp | Determinar IDs y tipos de propiedades compatibles, invalidación y momento de aplicación |

### Criterios para un diseño por plugin

1. **Lectura independiente.** Verificar si el cargador abre la descripción del HDD antes de la fábrica y si la ruta está disponible en arranque frío. Registrar resultado con recurso presente, ausente e inválido.
2. **Identidad.** Confirmar dos registros independientes con IDs automáticos, títulos distintos y el mismo ID interno de botón. Cada acción debe llegar una sola vez a su propietario.
3. **Ciclo de vida.** Devolver el foco a Apps tras salir, retirar la segunda instancia sin callbacks tardíos y volver a abrirla. Mantener el ELF mapeado mientras pueda haber referencias.
4. **Distribución.** Solo tras superar las pruebas, definir nombres y versión de recursos en el SDK, validación de rutas relativas, límites de tamaño y política de actualización. Hoy `plugin.ini` carece de clave de registro HMI. Copiar un `hmi.xml` al directorio del plugin no lo activa.
5. **Compatibilidad.** Mantener el menú y la [página compartida](../hmi-native.md) disponibles cuando falle un recurso opcional. Probar primero en emulación antes de cambiar la integración de flash.

La ruta de XML compuesto mencionada arriba es una alternativa de diseño. Tampoco está implementada. No se ha demostrado que sea necesario modificar flash por cada app ni que sea posible evitar ese paso en todas las variantes.
