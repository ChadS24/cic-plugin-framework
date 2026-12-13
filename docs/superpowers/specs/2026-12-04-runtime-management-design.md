# CFW: dependencias, actualizaciones, salud y diagnóstico

## Objetivo solicitado

Completar los puntos 4, 5 y 6: dependencias/versiones comprensibles, actualizaciones
de plugins con vuelta atrás, protección ante aplicaciones bloqueadas y una pantalla
de diagnóstico con exportación al USB. Base: SDK/componentes de CFW 0.8, commit
417f9d8 en feature/agent-sdk. Conservar su trabajo; no partir de un main más antiguo.

## Enfoques

1. **Gestión en CFW, supervisión en el SDK y herramientas nativas fuera del HMI
   (propuesto):** catálogo comprueba compatibilidad, operaciones de archivos se
   ejecutan en un proceso auxiliar y la plantilla supervisa renderer/recuperación.
   Reutiliza el menú nativo actual y mantiene el cargador de flash pequeño.
2. Solo scripts y documentación: no permite explicar incompatibilidades ni ver
   salud/versiones desde el coche. Insuficiente para la petición.
3. Sustituir todos los módulos native por un sistema externo nuevo: ampliaría la
   tarea a otra arquitectura y rompería consumidores existentes. Fuera del alcance.

La primera es la recomendación técnica para aprobación. No se promete aislamiento
total de código nativo que ejecuta dentro de HmiMain.

## 4. Dependencias y actualización reversible de plugins

### Contratos y compatibilidad

- Conservar `min_framework` como versión de ABI, no confundirlo con la versión
  comercial CFW. Añadir requisitos opcionales de versión de CFW, LVGL y UI, y una
  lista acotada de dependencias de otros plugins instalados.
- Versiones comparables numéricas, con reglas documentadas y pruebas: normalizar
  formatos de dos/tres componentes; no ordenar lexicográficamente. No atribuir un
  orden inventado a versiones antiguas con etiquetas arbitrarias.
- Los plugins antiguos siguen admitidos con su contrato actual; solo se exigen
  requisitos nuevos cuando los declaran. El SDK nuevo genera todos los requisitos
  reales de sus bibliotecas. Mantener el contrato LVGL existente si no cambia ABI.
- Comprobar requisitos al instalar, al abrir y al autoarrancar. Explicar el motivo
  concreto: biblioteca/versión ausente, dependencia no instalada o desactivada,
  versión no comparable, ciclo o límite excedido. No cargar parcialmente el módulo.
- Detectar ciclos y acotar cantidad/profundidad. Las dependencias no autorizan
  compartir objetos BMW/LVGL ni cargar bibliotecas privadas de otra app en HmiMain.
- Avisar/bloquear una eliminación o rollback que deje incompatibles dependientes;
  ofrecer un estado consistente y una explicación, sin desinstalar en cascada.

### Publicación y vuelta atrás

- Preparar una versión nueva en staging, verificar inventario/checksums/metadata
  y arquitectura cuando el paquete ofrece recibo, y comparar lectura tras copia.
  Publicar `active` solo tras terminar todas las comprobaciones.
- Recibos SHA256 de paquetes nuevos verificables en QNX mediante herramienta
  nativa del framework; sin Python instalado en el coche. No depender de utilidades
  de shell ausentes. Los paquetes antiguos tienen una ruta de compatibilidad
  explícita con menos evidencia, no una verificación ficticia de hashes.
- Guardar versión activa y anterior mediante una única publicación por rename
  dentro del mismo filesystem; preservar lectura de active para instalaciones
  antiguas. Fallos antes de publicar dejan utilizable la versión anterior.
- Versiones instaladas son inmutables: no sobrescribir un mismo id/version con
  contenido diferente ni modificar bibliotecas que estén mapeadas. Reinstalar un
  paquete idéntico es idempotente. No hacer dlclose para actualizar un native.
- En **Gestionar apps → app**, mostrar **Volver a <versión>** cuando haya una
  anterior válida y compatible. Un native ya cargado necesita reinicio para usar
  otra biblioteca; indicarlo. Primera instalación puede abrirse sin reinicio.
- Conservar los archivos necesarios para versiones mapeadas hasta que no puedan
  tener callbacks/procesos activos; no borrar versiones anteriores como hace hoy
  pkg.sh. Priorizar preservación segura frente a limpieza automática agresiva.
- Probar copia incompleta, escritura fallida, interrupción en cada fase,
  publicación repetida, actualización de un native cargado y rollback repetido.
  Rename/sync probados en host no acreditan durabilidad frente a corte eléctrico
  en el HDD real; esa prueba permanece identificada.

El rollback de esta fase es de **plugins**. El framework conserva su instalador
USB y copias previas de flash; no se añade rollback automático de flash ni se
reorganiza el bootstrap como parte de esta tarea.

## 5. Salud y protección de aplicaciones

### Supervisión del renderer

- Añadir a la plantilla del SDK heartbeat real desde el bucle UI del renderer y
  plazos de arranque/ejecución. Un PID vivo sin progreso ya no cuenta como sano.
- El adaptador worker detecta timeout, pide terminar y aplica SIGKILL tras un plazo
  acotado si no responde. Recuperación independiente de UI/LVGL, incluido open
  parcial, pérdida de foco, salida normal y muerte del supervisor.
- No esperar ni hacer E/S bloqueante en callbacks HmiMain. Revocar callbacks al
  shutdown antes de devolver; limpiar/recolectar procesos fuera del hilo HMI.
- Corregir también la ventana conocida de reapertura mientras termina el renderer
  anterior: una apertura nueva no debe perderse ni recibir un EXIT antiguo.
- Sin reinicios automáticos infinitos. Distinguir cierre voluntario, pérdida de
  foco y fallos; ocultar una app por PDC no incrementa sus fallos.

### Política común del framework

- Introducir reporte público de salud de forma aditiva, con struct_size y ABI/capacidad
  versionados según corresponda. Encolado acotado/thread-safe; el callback no escribe
  al disco ni llama HMI sincrónicamente. Estados identificados por id y versión.
- Registrar fallos y bloqueo automático de la versión problemática tras **3 fallos
  en 10 minutos**. La apertura se rechaza con motivo claro y el autoarranque la omite.
  Conservar el bloqueo entre arranques; una versión nueva tiene su propia cuenta.
- **Gestionar apps** permite desactivar/activar manualmente y reactivar una versión
  bloqueada. Un rollback no debe aplicar por error fallos de otra versión.
- Plugins antiguos sin protocolo de salud figuran como **sin supervisión de progreso**;
  no se los declara sanos ni se los bloquea por falta de un heartbeat que nunca
  prometieron emitir. Mantener la protección global de autoarranque ya existente.
- Mantener snapshots/eventos estructurados acotados, persistidos fuera del hilo HMI.
  Si no se puede persistir, mostrar el fallo; no afirmar protección persistente.
- No añadir un watchdog que mate HmiMain ni fuerce reinicios del CIC. Los módulos
  native siguen siendo de confianza: un callback nativo bloqueado o un fallo dentro
  de ese proceso no se puede aislar como un renderer externo mediante este cambio.

## 6. Diagnóstico accesible desde Apps

- Añadir **Apps → Diagnóstico CFW**, usando la lista nativa existente para que siga
  disponible si la biblioteca gráfica o un renderer no funciona.
- Mostrar: versión CFW/ABI, versiones/contratos de bibliotecas, capacidades reales
  de teclas/foco y estado de servicios/supervisión. Datos desconocidos se indican
  como tales; no confundir compilación disponible con capacidad observada.
- Estado por app: versión activa/anterior, compatibilidad, habilitada/bloqueada,
  motivo, último fallo y presencia/ausencia de supervisión de progreso.
- Lista breve de últimos eventos/errores estructurados, con códigos estables y
  mensajes útiles. Marcar obsolescencia del snapshot si el worker no actualiza.
- Botón **Exportar informe al USB**: proceso auxiliar crea una carpeta nueva,
  confirma éxito/error y devuelve su ruta. No sobrescribir informes existentes;
  rechazar rutas inseguras y fallos parciales. Sin red ni subida de informes.
- Exportar solo metadata de CFW, versiones/capacidades, estados y eventos
  estructurados de esta función. No recorrer libremente data/ de plugins, firmware,
  claves, PRG, credenciales ni logs arbitrarios escritos por terceros.
- Disco, hashing, exploración de USB y exportación fuera de HmiMain. El panel
  consume un snapshot preparado; no cargar el proveedor gráfico dentro de HMI.
- Unificar versiones del framework/bibliotecas para SDK, instalador y diagnóstico,
  evitando textos divergentes mantenidos a mano en varios archivos.

## Herramientas, documentación y compatibilidad

- Ampliar el SDK/CLI y sus `.md`: nuevos requisitos, salud/heartbeat, fallos y
  reactivación, rollback y formato del informe. Actualizar ejemplo y plantillas.
- Incluir las herramientas nativas nuevas y metadata en HDD/USB; no meter gestión,
  diagnóstico o hashes en el pequeño cargador de flash.
- Mismo entorno C89/C99, QNX 6.3 SH4 y Python stdlib host. Sin descargas/runtime
  Python en el coche ni paquetes externos obligatorios para usar el SDK.
- Trabajo sobre una rama que preserve el SDK de 417f9d8. No migrar N57 o AA ni
  prometer que reciban supervisión sin adaptar sus consumidores explícitamente.
- No hacer push/merge ni copiar al USB físico o vehículo como consecuencia implícita.

## Aceptación

1. Tests host de comparación/versiones/dependencias/ciclos, compatibilidad legacy
   y bloqueo de operaciones que romperían dependientes.
2. Tests de transacción con fallos inyectados: active/previous coherentes y versiones
   cargadas preservadas; rollback publicado, actualización idempotente y archivo
   alterado rechazado según evidencia declarada por el paquete.
3. Tests de UI nativa: filas/selecciones/capacidades/estados, activar/desactivar,
   rollback y exportación sin cambiar la selección de otra app al refrescar catálogo.
4. Linux: renderer bloqueado vivo, timeout de arranque, SIGTERM ignorado, caída,
   foco/PDC, cola saturada, reapertura durante cierre, guardian y host lease revocado.
5. Bloqueo tras fallos, persistencia/reinicio, eventos voluntarios no penalizados,
   separación de versiones y reset explícito; exportación USB sin sobrescrituras.
6. Build SH4/ELF, paquete CFW y SDK nuevo; generar una app fuera del checkout,
   preview 800/1280, compilar y empaquetar con el nuevo contrato de salud.
7. Pruebas existentes conservadas. Distinguir host/SH4, emulación y vehículo;
   límites de persistencia/HDD y callbacks native no aislables quedan documentados.

## Estado

Diseño concreto preparado para revisión; implementación pendiente de aprobación.
