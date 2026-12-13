# Plugins CFW: formato, catálogo e instalación desde USB

> **Rama feature/native-hmi.** La [guía de entradas directas](rutas-hmi.md) describe la variante sin Apps. Las menciones a Apps corresponden al paquete estándar o a pruebas anteriores. En el laboratorio actual CFS inicia la carga en segundo plano y los plugins se gestionan desde Ajustes CFW.

Estado: especificación v1 (2026-12-03). Nada de esto está probado en coche.

## Decisiones del usuario (2026-12-03)

- Un plugin mínimo declara id, nombre, versión y, opcionalmente, requisitos.
- El runtime instala, actualiza y desinstala desde su propio menú.
- USB: carpeta `/plugins`, una subcarpeta por plugin.
- Instalar si no existe; actualizar si la versión es **distinta** (sin orden de
  versiones); desinstalar desde el menú (elegir app → "Desinstalar").
- Al actualizar se borra la versión anterior cuando la nueva queda activa.
- Android Auto debe poder ser un plugin con el mismo menú que tiene hoy.

## Descriptor `plugin.ini`

INI de una sección. Se eligió INI y no JSON: el runtime es C sin dependencias y vive
dentro de HmiMain; el parser INI es pequeño y fácil de acotar.

```ini
[plugin]
id=lvgl-demo          ; obligatorio. [a-z0-9-], 1..31, igual al nombre de la carpeta
name=Demo LVGL        ; obligatorio. Texto de la fila (ASCII/Latin-1), 1..31
version=1.0.0         ; obligatorio. Texto opaco 1..15 [A-Za-z0-9._-]; solo se compara por igualdad
type=exec             ; opcional. exec (defecto) | native
exec=run.sh 15        ; type=exec: comando relativo a la carpeta del plugin
lib=module.so         ; type=native: biblioteca relativa a la carpeta del plugin
min_framework=1       ; opcional. ABI mínima del runtime CFW (entero)
autostart=1           ; opcional, solo native. Cargar al encender (0 por defecto)
```

Reglas: líneas `clave=valor`; `;` o `#` inician comentario; espacios alrededor de
clave y valor se recortan; claves desconocidas se ignoran (compatibilidad hacia
delante); una clave obligatoria ausente o inválida hace el plugin **inválido** y no
instalable. Tamaño máximo del archivo 2 KiB.

Requisitos: solo `min_framework` en v1. Es un mínimo: un plugin con
`min_framework=1` sigue funcionando con runtime 2, 3... Si es mayor que la ABI del
runtime, en el USB no se ofrece instalarlo, y si ya está instalado (p.ej. tras bajar
de versión el framework) la fila de Apps muestra `Nombre (requiere CFW N)`, no se
abre ni se autoarranca y la etiqueta pide actualizar CFW.

Compatibilidad entre versiones: subir el framework (ABI 1 -> 2 -> ...) solo para
añadir cosas compatibles; actualizar CFW con el instalador no toca `apps/`. Un cambio
incompatible del contrato native exige subir `CICFW_MODULE_ABI_MAJOR`: los native
viejos siguen en la lista, pero al abrirlos la etiqueta dice `requiere actualizar la
app`. Los `exec` no dependen de esa ABI. Otros requisitos (variante CIC, espacio)
se añadirán como claves nuevas cuando exista un caso real.

## Tipos

| Tipo | Dónde corre | Para qué | Riesgo |
|---|---|---|---|
| `exec` | proceso propio lanzado por el runtime | demos LVGL, herramientas, servicios | aislado: si cae, HmiMain sigue |
| `native` | `.so` cargado en HmiMain por el runtime | apps que necesitan menú, terminalUI, eventos o datos del coche (AA) | un fallo puede reiniciar el CIC; solo plugins de confianza |

El módulo `native` exporta `cicfw_module_query` y devuelve `CicFwModuleV1`.
El contrato V1 aparece en la ABI de framework 2. La ABI 3 añade gráficos y
entrada, la 4 centraliza logs y procesos hijos. La página BMW llegó en 0.8.5
sin cambiar el número de ABI. Ver [compatibilidad](historial.md) y comprobar
tamaño y capacidades del host antes de usar extensiones.

| Función | Cuándo |
|---|---|
| `init(host, &self)` | autoarranque o primera apertura (o tras borrarlo y reinstalar la misma versión) |
| `rows(self, rows, max)` | cada repintado de su página; el runtime añade `« Volver` |
| `select(self, fila)` | fila pulsada; `CICFW_SEL_BACK` vuelve a Apps |
| `event(self, kind, id, parcel)` | acciones 112–117, teclas y visibilidad normalizadas, datos 230..243, `FOCUS` al volver de pantalla completa |
| `shutdown(self)` | al borrar el plugin o cerrar el runtime |

Servicios del runtime (`CicFwHostV1`): `refresh` (cualquier hilo), `enter_fullscreen`
/ `leave_fullscreen` (dispara eventos 23 / 24; solo desde callbacks), `set_message`
(etiqueta, solo errores), `log`, `parcel_bytes`, `dir` y `native_app`
(`bmw::PluginApp*`, para módulos como AA que hablan con el framework BMW).

Reglas: todas las llamadas al módulo llegan en el hilo HMI, nunca a la vez. El `.so`
nunca se descarga (sin `dlclose` en HmiMain): actualizar un native ya cargado da
`reinicio pendiente` hasta reiniciar HmiMain. Ejemplo: `examples/native-demo`
(contador, pantalla completa, teclas); el build lo deja en
`out/pkg/usb/plugins/native-demo`. Así AA conservará su menú (Connect, Disconnect,
Zoom Mode, Switch Audio, Logging, "Screen: …") como filas del módulo y su vídeo en el
terminalUI reservado. Migrar AA es un trabajo aparte; `cic-aa-plugin` no se modifica
desde aquí.

## Autoarranque (`autostart=1`)

Para servicios que deben correr sin abrir el menú (autoconexión de AA). El bootstrap
crea un hilo en factory que espera 10 s y pide con `PluginApp::post` una carga del
runtime sin `open` en el hilo HMI; si falta el HDD reintenta cada 5 s (hasta 36 reintentos). Tras el primer aviso de capacidades
del bootstrap, incluso si vale cero, el runtime intenta abrir los módulos native
compatibles con `autostart=1`. Volver a abrir uno ya iniciado reutiliza la instancia.
Sin `post` la carga depende de entrar en Apps.

Salvaguardas contra un bucle de reinicios por un módulo roto:

- Archivo vacío `cicfw-noautostart` en la raíz del USB: se omite el autoarranque si el fichero está visible en `/fs/usb0` o `/fs/usb1` durante la comprobación. La apertura manual sigue disponible.
- `cicfw/autostart.fail` cuenta arranques con autoarranque que no llegaron a 2 min
  estables. Con 2 seguidos se desactiva; la etiqueta de Apps lo avisa. Instalar,
  actualizar o borrar cualquier plugin (`pkg.sh`) borra la cuenta.
- Es un contador global. No identifica qué módulo falló. Si no se puede programar el temporizador, se elimina el contador para evitar un bloqueo artificial. Buscar `autostart` en `framework.log` y correlacionar el ID con el log del plugin.

Pendiente de emulador/coche: que `post` desde un hilo propio funcione antes de
entrar en Apps, y qué hace `enter_fullscreen` si se pide fuera de la pantalla Apps.

## Reserva en la flash para `native`

El XML de la flash solo se lee al arrancar HmiMain. Para no reflashear al migrar AA,
`CFW.xml` reserva desde ya (IDs de `reserved.h`):

| Elemento | ID | Uso |
|---|---|---|
| `terminalUI` | 20 | pantalla completa con entrada iDrive (property 26 = `2,0,8`, como AA) |
| `raAction` del terminalUI | 112 | teclas/giro hacia el runtime (trampolín ya registrado) |
| `hmiAction` → 20 / → 10 | 21 / 22 | entrar en terminalUI / volver a Apps |
| `actionEvent` | 23 / 24 | el runtime los dispara con `triggerEvent` para 21 / 22 |
| Estado de barra / acción de navegación / evento | 30 / 31 / 32 | [Página compartida de 0.8.5](hmi-native.md) |
| Acciones de página | 113–117 | botón, opción y tres herramientas |
| Modelos de página | 150–160 | textos, booleano e iconos |

## Disposición en HDD

```text
/mnt/hbdebug/cicfw/
  runtime.so
  pkg.sh                     # instalador (proceso aparte)
  pkg.status                 # estado de la última operación (lo escribe pkg.sh)
  apps/<id>/active           # una línea: versión activa
  apps/<id>/<version>/       # copia literal de /plugins/<id> del USB
```

## Operaciones

Las ejecuta `pkg.sh` en un proceso aparte lanzado por el runtime; el hilo HMI nunca
copia ni borra. Una operación a la vez (lock `pkg.lock`).

- **Instalar / actualizar** `<id>`:
  1. Copiar `USB/plugins/<id>` a `apps/<id>/<version>.tmp`.
  2. Renombrar a `apps/<id>/<version>`.
  3. Escribir `active.tmp` y renombrarlo a `active`.
  4. Borrar las demás carpetas de versión de `<id>`.
  Un corte antes de 3 deja activa la versión anterior; restos `.tmp` se borran en la
  siguiente operación sobre ese id.
- **Desinstalar** `<id>`: si es `exec` y está en marcha, se termina antes; borrar
  `apps/<id>`. Un `native` cargado recibe `shutdown` y no se descarga hasta reiniciar
  HmiMain; reinstalar otra versión muestra `reinicio pendiente` al abrirla.

`pkg.status`: una línea `ok|error <op> <id> <detalle>`; el runtime la muestra en la
siguiente actualización de la lista.

USB: primero `/fs/usb0/plugins`, luego `/fs/usb1/plugins` (pendiente de confirmar
montajes reales en coche).

## Menú (una sola lista, páginas del runtime)

Diseño del usuario (2026-12-03). La pantalla Apps de la flash solo tiene la lista
y una etiqueta de mensajes (vacía salvo error; el progreso va en la fila `Operación en curso...`); sin botones.

| Página | Filas | Al pulsar |
|---|---|---|
| Apps | una por app instalada; `Reiniciar CIC (aplicar cambios)` solo si hay un native nuevo o actualizado desde el arranque; al final `Gestionar apps` | app: abrir; Reiniciar: confirmación; `Gestionar apps`: ir a Gestionar |
| Reiniciar | `Reiniciar ahora`, `« Volver` | `sync` + `sysmgr_reboot()` (igual que `dspload sysreboot` de AA); Volver: Apps |
| Gestionar | primero `+ Nombre` (solo en el USB, instalable); luego las instaladas, con `• ` delante si el USB trae otra versión; al final `« Volver` | `+`: instalar; instalada: Opciones; Volver: Apps |
| Opciones | `Actualizar a <versión>` (solo si el USB trae otra versión), `Borrar <nombre>` y `« Volver` | ejecuta (o no) y vuelve a Gestionar |

Mientras `pkg.sh` trabaja, Gestionar muestra `Operación en curso...` arriba y no
acepta instalar ni borrar. El runtime sondea `pkg.lock` con `PluginApp::post` y
repinta al terminar (sin validar en emulador). No se listan plugins del USB
inválidos ni los que requieren un CFW más nuevo. BACK del iDrive sale de Apps
(vuelve a CD/Multimedia): por eso las páginas interiores tienen `« Volver`.
Validado en IDEmu 2026-12-03: instalar desde USB, repintado automático al acabar
(`poll done`), abrir la demo LVGL y borrar. `« Volver` solo en tests de host.

## HMI BMW 0.8.5

Instalar juntos bootstrap, XML y runtime. Reiniciar HmiMain tras actualizar.
ABI 4 aditiva. Antes de leer hmi_page comprobar struct_size con offsetof
(ver examples/native-demo/native_demo.c), puntero y CICFW_HOST_CAP_HMI_PAGE.
Solo llamar desde select o event de tipo CICFW_MOD_EV_ACTION del módulo en primer
plano. La primera llamada abre la página 30, las siguientes reemplazan el contenido.
Pasar NULL para volver. El retorno 0 significa enviado, -1 indica rechazo local.
La navegación se difiere hasta salir del callback. FOCUS 1 indica regreso al módulo.

CicFwHmiPageV1 presta título, etiqueta, botón, texto de opción y tres ayudas UTF-8
durante la llamada. NULL vacía el campo. El adaptador limita cada texto a 95 unidades
UTF-16 y sustituye los caracteres fuera del BMP. checked controla el radiobutton.
La lista usa rows/select y Volver. Las acciones BUTTON, RADIO y TOOL1..3 usan
CICFW_HMI_* (113..117). El plugin decide el nuevo valor al recibir la acción.
Los tres iconos fijos proceden de referencias de PIM, su aspecto queda por verificar.

El XML reserva la estructura de toolbarHmiState, separator y controles. PluginApp
expone updateModel para BasicString, DataTableBase y bool en libAppFramework.A.so.
No se identificó un constructor público de controles en ejecución. HmiMain contiene
también image, gauge, input, checkbox, chart y locationInput. El gauge de PIM es
Date. Falta validar tipos, transporte de imágenes y esquemas antes de exponerlos.
La demo simula pistas y cambios de estado sin reproducir audio.


Para elegir la ubicación de un plugin en el laboratorio consulta [menús y gestión desde Ajustes](rutas-hmi.md).

Consulta [los componentes nativos y sus variantes](componentes-cic.md) y [la guía de iconos preinstalados](recursos-cic.md).
