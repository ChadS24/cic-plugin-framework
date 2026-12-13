# XML por plugin en CIC HIGH

Análisis estático del firmware local, 13 de diciembre de 2026. Sin prueba de carga.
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
