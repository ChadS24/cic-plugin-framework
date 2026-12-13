# Componentes nativos y puntos de entrada

[Índice completo por línea de HmiGen_GenerationRules.xml](componentes.csv) · [Galería y referencias](recursos-cic.md) · [API de CFW](hmi-native.md) · [Pruebas del reproductor](player-lab.md)

## Qué podemos utilizar hoy

En IDEmu se vio una pantalla propia de Sonora con una portada PNG, tres líneas de texto, progreso y una barra de tres acciones. Cambiaron la pista y el icono central. Portada mostró XML externo en RAM e iconos preinstalados. Son aplicaciones BMW de laboratorio registradas al arrancar. La carga en caliente, el vehículo y la exposición de estos controles en la API pública siguen pendientes. Las pistas son simuladas.

Para reproducir el recorrido sigue [el laboratorio](hmi-lab.md), [el generador](../tools/build_player_lab.py) y [el código](../examples/hmi-lab/player.cpp). Identifica primero el estado, luego sus componentes y por último las acciones y modelos que consume cada uno. Un modelo puede cambiar sin reconstruir el XML. La existencia de una regla solo acredita que hay una plantilla en este firmware.

## Las 33 reglas de estados y controles

La clase pertenece al HMI. El peer selecciona la presentación. Variantes separadas por barras siguen el mismo orden que sus peers. Una sola cifra se aplica a todas las variantes de esa fila.

| Tipo | Variante | Clase | Peer | Función o precaución |
|---|---|---|---|---|
| hmiState | base | CHmiContainer | 5001 | Pantalla normal, usar ID distinto de cero |
| popupHmiState | base | CHmiContainer | 5001 | Ventana emergente |
| terminalUI | base | CHmiContainer | 5023 | Superficie TerminalUI |
| toolbarHmiState | base | CHmiContainer | 5020 | Pantalla con barra como Sonora |
| label | base / Richtext / Html / Info | CHmiButton | 2005 / 2028 / 2031 / 2019 | Texto. La clase compartida no implica acción |
| image | base | CHmiButton | 2027 | Imagen del cuerpo, probada con portada |
| separator | base | CHmiButton | 2011 | Separación visual |
| chart | base | CHmiList | 3069 | Gráfico, falta probar datos y ejes |
| list | base / Richtext / HeaderAndDetail / Calendar | CHmiList | 3047 / 3070 / 3068 / 3068 | Lista simple, enriquecida, detalle o calendario |
| button | base / Info / Richtext / spellWord | CHmiButton | 2005 / 2019 / 2028 / 2010 | Acción. spellWord se selecciona por actionType |
| gauge | base / Balance / Progress / Time / Date / BigNumber | CHmiGauge | 4033 / 4033 / 4034 / 4046 / 4046 / 4046 | Indicador. Progress de Sonora usa 0 a 100 |
| checkbox | base | CHmiButton | 2008 | Casilla |
| radiobutton | base | CHmiButton | 2009 | Opción, aparece en PIM |
| input | base | CHmiContainer | 5005 | Entrada con modelos de resultado y sugerencias |
| inputresultlist | base | CHmiContainer | 5001 | Regla auxiliar, uso directo como etiqueta pendiente |
| toolbarButton | base | CHmiButton | 2018 | En PIM se escribe button dentro de toolbarComponents |
| toolbarGauge | base / slidableContent | CHmiGauge | 4043 / 4044 | Indicador de barra |
| locationInput | base | CHmiContainer | 5001 | Entrada de ubicación |

## Las 12 reglas de aplicación

`applicationType` determina la regla de entrada. `entryListID` identifica la lista de destino. Las dos últimas columnas son imageId cortos derivados de los handles de `entryPointEffect`. Para un reproductor, Multimedia apunta a 27003. Estos dos gráficos son los del acceso al menú y se eligen independientemente de los botones internos.

| Tipo | Lista | Activo | Inactivo |
|---|---|---|---|
| Predeterminado | 21006 | 56980 | 56965 |
| Settings | 21006 | 56980 | 56965 |
| ServiceMenu | 21530 | 56980 | 56965 |
| DebugApplication | 21519 | 56980 | 56965 |
| Multimedia | 27003 | 56974 | 56951 |
| Navigation | 16004 | 56976 | 56957 |
| Radio | 15004 | 56977 | 56960 |
| Phone | 19005 | 57341 | 57324 |
| OnlineServices | 24011 | 57337 | 57322 |
| TerminalUI | 24014 | 57337 | 57322 |
| VehicleInformation | 23004 | 57326 | 57318 |
| Addressbook | 18011 | 57325 | 57317 |

## Modelos, acciones y eventos

El bloque de cadenas de HmiMain entre los offsets aproximados `0x1125420` y `0x1125b80` proporciona términos de búsqueda. Encontrar una cadena no confirma que se acepte en cualquier XML local. Antes de probar una combinación busca el ejemplo de PIM o TerminalUIApp y conserva su jerarquía.

- Estructura de aplicación y estados. `pluginApp`, `applicationType`, `applicationWeight`, `entryButton`, `hmiStates`, `components`, `optionComponents`, `toolbarComponents`, `doubleHmiState`, `firstHmiState`, `secondHmiState`, `hmiControlId`.
- Datos. `models`, `model`, `imageModel`, `linkModel`, `textModel`, `textModel1`, `textModel2`, `raDataModel`, `sidDataModel`, `textIdModel`, `imageIdModel`, `formatDataModel`, `raListModel`, `raChartModel`, `raGaugeModel`, `raBoolModel`, `raImageModel`, `raDataRequestModel`, `tooltipModel`, `raIntModel`.
- Contenido. `text`, `tooltipText`, `textId`, `speechTextId`, `synonyms`, `imageId`, `sid`, `preinst`, `source`, `listContent`, `lines`, `line`, `cells`, `cell`, `resultModel`, `suggestModel`, `xAxisMin`, `xAxisMax`, `yAxisMin`, `yAxisMax`, `xAxisStep`, `yAxisStep`.
- Acciones. `actions`, `action`, `selectAction`, `changeAction`, `suggestAction`, `resultAction`, `raAction`, `linkAction`, `hmiAction`, `combinedAction`.
- Condiciones y cambios. `properties`, `property`, `value`, `condition`, `conditionValue`, `conditionType`, `conditionModel`, `assignments`, `assignment`.
- Eventos. `events`, `popupEvent`, `focusEvent`, `promptEvent`, `statusbarEvent`, `actionEvent`, `multimediaConnectionEvent`, `internetConnectionEvent`, `multimediaInfoEvent`.

PIM aporta ejemplos de `raListModel` con líneas y celdas, `raBoolModel`, `raGaugeModel` de fecha, `imageIdModel`, `formatDataModel`, `raDataRequestModel`, acciones combinadas, asignaciones y `actionEvent`. Para alternar dos imágenes propias consulta el modelo 121 del reproductor. El modelo 106 contiene la portada. Las acciones 113, 114 y 115 corresponden a anterior, reproducción simulada y siguiente.

## Diagnóstico de una pantalla incompleta

1. Si faltan textos o imágenes revisa la propiedad 3. Con false quedaron ocultos en Sonora y con true aparecieron.
2. Si se solapan, revisa 20 y 21 para posición relativa X e Y. Las propiedades 9 y 10 reservan dimensiones del control. Una portada de 160 píxeles siguió midiendo 160 en un hueco de 240. Prepara la imagen al tamaño deseado.
3. Si aparece el icono incorrecto revisa el modelo local y su imageId en [la guía de recursos](recursos-cic.md). El foco puede cambiar el contraste de la máscara.
4. Si el botón no responde revisa que exista su acción en el XML y que la biblioteca procese ese número. Las actualizaciones independientes de varios modelos pueden dejar un estado intermedio visible.
5. PIM usa propiedades 1, 2, 3, 6, 7, 17, 35 y 37. TerminalUIApp usa 1, 2, 22 y 26. La función de 35 sigue pendiente de aislar. Compara HLA con HLC manteniendo los mismos recursos y registra geometría y foco antes de generalizar.

La prueba con `bmw::Image` mantiene las imágenes vivas durante el proceso. Queda por resolver la destrucción de objetos antes de admitir carátulas cambiantes en el SDK. Consulta [límites de la integración](abi/hmi-plugin-resources.md).
