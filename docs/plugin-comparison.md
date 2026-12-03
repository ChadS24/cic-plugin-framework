# Comparación con el plugin CIC funcional

Revisión de código local: 2026-12-02. El usuario confirma que el plugin funciona.
Esta revisión no repite pruebas de coche ni extiende esa confirmación a capacidades
que el plugin no utiliza. Procedencia y hashes: [ABI](abi/cic-sh4.md).

## Resultado

La separación flash/HDD y la ABI propuestas encajan. El diseño inicial necesitaba
corregir carga en factory, apertura posterior y descripción del threading/build.
Ya están corregidas en especificación, contratos y plan. No se modificó Android Auto.

| Tema | Evidencia del plugin | Resultado para framework |
|---|---|---|
| Descriptor | AAPlugin.cpp: CicPluginAppInfo, assert 20 bytes, create+12/destroy+16 | conservar exactamente el patrón CIC |
| Creación | aap_create construye PluginApp nativa y registra handlers | bootstrap hace lo mismo; no subclass/vtable NBT |
| Carga HDD | onConnect hace dlopen(AAP_LIB, 2), luego dlsym de funciones C | corregido: cargar al entrar en Apps (foco del estado) o al pulsar Abrir, no en factory |
| UI inicial | create evita updateModel antes del inicio del adaptador | preservar texto XML y actualizar al abrir |
| Apertura runtime | AA onConnect actúa inmediatamente tras cargar biblioteca | añadido open explícito después de attach; no esperar otro foco |
| Errores de biblioteca | onConnect informa de archivo ausente/carga fallida/incompatibilidad | bootstrap necesita updateModel y handler propio; no es solo constructor/dlopen |
| Persistencia de código | biblioteca AA permanece cargada | coherente: sin hot unload en V1 |
| Destrucción | aap_destroy invoca deleting destructor nativo vtable[1] | conservar; detener runtime antes |
| UI desde workers | ui/UiGuard usa mutex, no dispatch universal | UI-only del framework es política nueva; dispatcher por validar |
| Llamadas HMI privadas | ejecutor IBA captura/verifica ProcUnit y perfil | no copiar direcciones ni exportar detalles a apps |
| Build | GCC 3.3.5, SH4 LE, sin RTTI/excepciones, ld -z defs | adoptar método probado, sin libstdc++ ajena |
| Tamaño ELF | build_plugin no invoca strip sobre AAPlugin.so | 81 KiB no es mínimo ni tamaño stripped demostrado |
| Instalación | .so/XML/manifest en EFS; biblioteca/ejecutables HDD | mantener reparto, cero crecimiento flash por app |
| Variante ro | instalador replica XML/manifest bajo hbuser cuando existe | comprobar ro efectivo; no asumir EFS único punto de descubrimiento |
| Menús | XML fijo con botones/label/terminalUI | lista dinámica con DataTable probada en emulador (abi/cic-sh4.md); coche pendiente |

## Capacidades respaldadas y trabajo nuevo

Respaldado por el patrón funcional: plugin mínimo nativo, acciones, modelos de texto,
carga SH4 desde HDD y llamadas entre bibliotecas mediante símbolos C.

Nuevo: loader genérico versionado, catálogo HDD, listas nativas, asignación de IDs,
contrato de módulos, recuperación del runtime y protocolo de servicios. Requieren
implementación/pruebas propias; el funcionamiento de AA no las demuestra.

## Límite del objetivo de tamaño

16 KiB es un objetivo propuesto, no un resultado obtenido del plugin. El coste ELF,
constructor, imports, handler y XML debe medirse con el build real. La captura
histórica de flash al 99% no sustituye df actual ni el margen para escritura temporal.
