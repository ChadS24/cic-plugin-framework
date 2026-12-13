# Reproductor BMW experimental en IDEmu

El [generador](../tools/build_player_lab.py) crea `out/hmi-lab/player.zip` con manifiestos, bibliotecas SH4, XML y sumas SHA-256. Ejecutar `python tools/build_player_lab.py` desde la raíz y aplicar el procedimiento de [laboratorio](hmi-lab.md) en una imagen limpia. No mezclar con mixed.zip porque se reutilizan HLA y HLB. El ZIP no contiene instalador de vehículo.

El XML base usa toolbarHmiState, una barra de tres acciones y modelos de título, artista y álbum. Las reglas de generación del CIC definen CHmiGauge de tipo Progress entre 0 y 100. El código usa updateModel(unsigned,int) para la posición y bmw::Image para la ilustración PNG. Las acciones 113, 114, 115 y 116 corresponden a anterior, reproducción simulada, siguiente y avance manual. La 117 replica reproducción en el cuerpo de la pantalla.

| Nombre | Distribución solicitada | Iconos |
|---|---|---|
| HLA / Sonora | Posición y tamaño explícitos | PNG propios |
| HLB / Portada | Igual, XML externo | Preinstalados de PIM |
| HLC / Estudio | Posición y tamaño, propiedad 35 activa | PNG propios |
| HLD / Disco | Posición y tamaño, propiedad 35 activa | Preinstalados de PIM |
| HLE / Artista | Flujo vertical, portada primero | PNG propios |
| HLF / Radio | Flujo vertical, portada primero | Preinstalados de PIM |

Los pares aíslan el origen de los iconos. HLB es la única descripción externa y usa el mismo alias de RAM que la prueba mixta. El resto de descripciones se leen junto a cada biblioteca.

El nombre del manifiesto es independiente del título del menú. Cada ELF guarda estado de demostración en su propia biblioteca. Las pistas y el avance son simulados. No hay reloj de reproducción ni conexión a un servicio de audio.


## Evolución en IDEmu

En la primera prueba se mapearon las bibliotecas pero faltaron las entradas en Multimedia. Al regenerar las descripciones con cabecera XML entre comillas dobles, una etiqueta por línea y salto de línea final aparecieron las entradas. También se añadieron controles de comparación, por lo que queda sin aislar qué detalle de formato fue decisivo.

En la primera versión visible de Portada, el HMI dibujó la barra, tres textos, progreso y un botón. La imagen al final del flujo quedó recortada. La selección central cambió Reproducir a Pausa y la inferior cambió Horizonte / Vega Norte / Costa azul a Kilometro cero / Nadia Sol / Asfalto. El indicador pasó de 32 a 0. La siguiente serie coloca primero la imagen.

## Recursos gráficos y límites de la ABI

El script genera el PNG RGB de portada de 160 × 160 y cuatro PNG RGBA de 40 × 40 para anterior, reproducir, pausa y siguiente. Se incorporan como arrays constantes en cada ELF que los necesita. La variante con imágenes propias convierte los modelos de barra 120, 121 y 122 en `raImageModel`. El modelo 106 recibe la ilustración. El cambio entre reproducir y pausa reutiliza el modelo 121.

Se contrastaron los imports de las aplicaciones con las bibliotecas SH4 de la extracción local. En libCoreFramework.A.so el constructor `_ZN3bmw5ImageC1EPKhj` recibe datos y longitud. En libAppFramework.A.so se usan `_ZN3bmw9PluginApp11updateModelEjRKNS_5ImageE` y `_ZN3bmw9PluginApp11updateModelEji`. No se publica el objeto BMW en el SDK. La reserva de 128 bytes para la clase privada es experimental. La prueba mantiene una portada y hasta cuatro iconos en memoria durante la vida del proceso. Falta resolver su destrucción antes de ofrecer una API para imágenes arbitrarias o carátulas cambiantes.

La primera variante con propiedad 3 a false ocultó las imágenes y textos correspondientes. Los botones de la barra sí mostraron los PNG propios. En la variante final se pide true. La posición solicitada por cada XML se debe comparar con la salida real. El generador comprueba referencias de acciones y modelos, permite repetir IDs de propiedades en controles distintos y registra el hash de cada fichero en `sha256.json`.


## Resultado final en IDEmu

Los 18 ficheros de la imagen de prueba coincidieron con el recibo del ZIP. En Sonora se vio la portada completa a la izquierda, tres líneas a la derecha y una barra de progreso debajo de ellas. El HMI respetó la separación de columnas solicitada mediante las propiedades 20 y 21. Las propiedades 9 y 10 se enviaron como dimensiones del control. La imagen de 160 píxeles conservó su tamaño dentro del espacio solicitado de 240. La propiedad 3 activa hizo visibles los componentes.

Se observó el cambio del icono central al pulsar reproducir, la etiqueta Pausa y, al pasar a la pista siguiente, Kilometro cero / Nadia Sol / Asfalto con el indicador vacío. Las actualizaciones de modelos se dibujan por separado y pueden aparecer estados intermedios. El icono enfocado se ve oscuro sobre el fondo gris. En Portada se comprobó también la distribución con el XML externo en RAM y los iconos de PIM. No se verificó individualmente cada una de las otras cuatro variantes.

La portada es común a las tres pistas. Esto demuestra presentación de PNG y sustitución de iconos en la aplicación BMW experimental. No demuestra reproducción, registro en caliente, integración en la API pública de CFW ni funcionamiento en vehículo.


Consulta [los componentes nativos y sus variantes](componentes-cic.md) y [la guía de iconos preinstalados](recursos-cic.md).
