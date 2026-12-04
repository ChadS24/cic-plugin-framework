# SDK CFW para agentes y componentes comunes

## Petición y objetivo

El usuario solicita un SDK práctico, los componentes comunes propuestos para CIC
y, sobre todo, documentación Markdown para agentes que desarrollen los plugins.
El SDK binario actual existe (`out/CFW-lvgl-sdk.zip`), pero no proporciona todavía
un proyecto gráfico inicial, comandos de trabajo completos ni instrucciones para
agentes. Este trabajo completa ese recorrido dentro de CFW.

Resultado esperado: un agente recibe el SDK, lee `AGENTS.md`, genera un plugin,
construye una interfaz con componentes CFW, la prueba en host y entrega un ZIP
instalable desde Apps. No necesita consultar el código privado de CFW, firmware,
clases BMW ni el repositorio N57.

## Enfoques y propuesta

1. **Kit completo y componentes compartidos de CFW (propuesto):** biblioteca UI,
   cabeceras públicas, plantilla gráfica funcional, CLI y documentación distribuida
   juntos. Más trabajo inicial; concentra las reglas de navegación y diseño en
   el framework y deja al plugin su comportamiento específico.
2. Solo cabeceras, ejemplo y documentos: facilita comenzar, pero cada plugin
   termina copiando widgets y navegación. Insuficiente para los componentes
   comunes solicitados.
3. Generador de pantallas declarativas y editor visual: introduce otro lenguaje
   y más herramientas. Fuera del alcance; los agentes ya pueden escribir C.

La primera opción es la recomendación técnica; no se atribuye al usuario una
elección de detalles de implementación que todavía no ha revisado.

## Entregables

### SDK distribuible y CLI

- ZIP completo `out/CFW-sdk.zip`, utilizable extraído fuera del checkout, con
  cabeceras, bibliotecas SH4/host disponibles, licencia, documentación, herramientas
  y plantilla. Manifiesto de integridad para el kit completo, además del contrato
  gráfico existente. No distribuir fuentes del motor LVGL ni bibliotecas BMW.
- Python como entrada común: `cfw.py new`, `check`, `build`, `preview` y `package`.
  Windows con toolchain QNX existente; host GCC para preview/pruebas. Sin introducir
  Node, CMake, paquetes Python obligatorios ni descargas implícitas en plugins.
- `new` valida ID/nombre/directorio y nunca sobrescribe un proyecto existente.
- `check` verifica SDK/dependencias, manifiesto del plugin y herramientas necesarias;
  distingue host de SH4. Mensajes con la acción para resolver el error.
- `build` compila únicamente fuentes del plugin contra bibliotecas de CFW.
- `preview` ejecuta la interfaz real en host y produce capturas a 800×480 y
  1280×480, con una secuencia reproducible de eventos iDrive para probar navegación.
  No se exige añadir un editor visual ni una ventana interactiva en esta fase.
- `package` verifica arquitectura/imports/contratos y emite ZIP `plugins/<id>/`
  y recibo de hashes. Nunca instala al USB físico, vehículo o flash.

### Componentes UI propiedad de CFW

- Biblioteca `libcicfw-ui.so.1` instalada por CFW en HDD. API pública C en
  `cicfw/ui.h`, enlazada con el LVGL compartido ya existente. Solo renderers;
  bootstrap, runtime y adaptadores HmiMain no adquieren dependencia LVGL/UI.
- Tema común legible y escalado para 800×480 y 1280×480, usando las fuentes del SDK.
  El plugin conserva el contenido y puede personalizar colores/estilos soportados.
- Primera versión: marco de pantalla con título/estado, lista/menú seleccionable,
  pestañas, diálogo de confirmación, tarjeta de valor e indicador tipo aguja.
  Los valores ausentes se representan explícitamente, no como una medición cero.
- Selección/foco claramente visibles y navegación común con iDrive. No crear un
  sistema completo de temas, animaciones o nuevos widgets fuera de estos seis tipos.
- Entrada normalizada `CicFwKeyEventV1`: giro cambia selección; pulsación activa;
  izquierda/derecha cambia pestaña cuando corresponda; BACK cierra primero el
  diálogo o vista secundaria y devuelve una solicitud de salida cuando no queda
  nada que cerrar. La aplicación puede consumir eventos antes del manejo común
  para comportamientos específicos, sin romper el contrato de salida/foco.
- Ignorar releases y giros de cero pasos; limitar trabajo por evento, respetar
  límites de listas y definir el comportamiento de listas vacías y extremos.
  MENU/PDC se gobiernan por la visibilidad real; no inventar una tecla MENU.
- No transferir objetos LVGL, estado de UI ni memoria C++ por la ABI del módulo.

### Proyecto generado y ejemplo de referencia

- Plantilla gráfica completa, no pseudocódigo ni funciones pendientes: adaptador
  native mínimo, renderer separado, transporte de entrada/visibilidad y recuperador
  sin LVGL. Reutilizar patrones ya contrastados, sin incluir diagnosis de N57.
- Infraestructura de ciclo de vida suministrada con la plantilla/SDK, claramente
  separada de los archivos de interfaz que debe editar el agente. No ampliar la ABI
  HmiMain ni crear otro servicio global en esta fase.
- Un ejemplo compacto muestra los seis componentes, la interacción iDrive y el
  cierre de un diálogo. Es también la prueba de extremo a extremo del SDK extraído.
- No migrar pantallas N57 como parte implícita de este trabajo. N57 0.2.0 debe
  seguir funcionando con el LVGL existente; no cambiar su navegación.

### Markdown orientado a agentes (entregable principal)

- `AGENTS.md` en la raíz del SDK: punto de entrada, orden de lectura, comandos,
  archivos editables, límites de arquitectura y definición de terminado.
- `AGENTS.md` en cada plugin generado: instrucciones autocontenidas relativas a
  su SDK/dependencias, sin rutas personales ni referencias obligatorias al checkout.
- Guías enlazadas: inicio rápido, API de componentes, ciclo de vida/iDrive/foco,
  build/preview/pruebas, empaquetado y diagnóstico de errores habituales.
- Recetas y ejemplos compilables: menú, pestañas, confirmación, actualización de
  un indicador y manejo de datos ausentes. Evitar pseudocódigo presentado como API.
- Una plantilla de encargo `.md` para un agente: objetivo del plugin, datos que
  aporta el usuario, restricciones, criterios verificables y comandos de entrega.
- Reglas concretas: SDK público fijado; no redefinir sus structs, recompilar LVGL,
  copiar backends privados o bloquear el hilo HMI; permisos de diagnóstico explícitos;
  no incluir credenciales/firmware; diferenciar pruebas host/SH4 y vehículo real.
- Las firmas reales viven en cabeceras; la documentación enlaza a ellas y muestra
  usos compilados en pruebas. Verificar que todas las rutas/comandos documentados
  existen en el ZIP distribuido.

## Compatibilidad y alcance

- Nueva versión de CFW para biblioteca UI/kit; conservar SONAME y contrato LVGL
  existentes si no cambian sus parámetros. ABI del módulo native sin cambios.
- Instalar framework y plugins por separado mediante los mecanismos existentes.
- El ejemplo usa datos locales/demostración. Sin catálogo en red, editor visual,
  nuevas fuentes de diagnosis, refactor general de N57 o integración Android Auto.
- Trabajar en una rama de CFW desde `origin/main` actualizado. No modificar otros
  proyectos para construir el SDK; se admiten proyectos generados de prueba en `out`.
- No copiar a E:, hacer push ni merge como parte implícita de este diseño.

## Criterios de aceptación

1. Extraer el SDK fuera del checkout, generar un proyecto nuevo y compilarlo sin
   fuentes privadas ni caché LVGL en el proyecto generado.
2. Ejecutar su UI host en ambas resoluciones y probar selección, pestañas,
   confirmación/cancelación/BACK, releases, cero pasos, extremos y lista vacía.
3. Compilar SH4 y verificar NEEDED/RPATH de bibliotecas CFW y ausencia de LVGL/UI
   en HmiMain y en el recuperador.
4. Probar pérdida/retorno de foco y muerte de procesos, con recuperación de overlay
   independiente de la disponibilidad de UI/LVGL.
5. ZIP de plugin e instalador CFW verificados, incluyendo instalación/desinstalación
   de la biblioteca UI. Contratos y dependencias incompatibles dan errores claros.
6. Un SDK alterado y una salida de generador que sobrescriba archivos se rechazan.
7. El agente puede completar el ejemplo siguiendo únicamente los `.md` del SDK;
   rutas, comandos y ejemplos documentados se verifican automáticamente.
8. No afirmar prueba en vehículo por superar las comprobaciones anteriores.

## Estado

Diseño aprobado por el usuario en chat el 2026-12-04; implementado y validado en host/SH4; vehículo pendiente.
