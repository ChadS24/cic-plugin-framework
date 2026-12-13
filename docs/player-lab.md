# Reproductor BMW experimental en IDEmu

El [generador](../tools/build_player_lab.py) crea `out/hmi-lab/player.zip` con manifiestos, bibliotecas SH4, XML y sumas SHA-256. Ejecutar `python tools/build_player_lab.py` desde la ra√≠z y aplicar el procedimiento de [laboratorio](hmi-lab.md) en una imagen limpia. No mezclar con mixed.zip porque se reutilizan HLA y HLB. El ZIP no contiene instalador de veh√≠culo.

El XML base usa toolbarHmiState, una barra de tres acciones y modelos de tÌtulo, artista y ·lbum. Las reglas de generaciÛn del CIC definen CHmiGauge de tipo Progress entre 0 y 100. El cÛdigo usa updateModel(unsigned,int) para la posiciÛn y bmw::Image para la ilustraciÛn PNG. Las acciones 113, 114, 115 y 116 corresponden a anterior, reproducciÛn simulada, siguiente y avance manual. La 117 replica reproducciÛn en el cuerpo de la pantalla.

| Nombre | DistribuciÛn solicitada | Iconos |
|---|---|---|
| HLA / Sonora | PosiciÛn y tamaÒo explÌcitos | PNG propios |
| HLB / Portada | Igual, XML externo | Preinstalados de PIM |
| HLC / Estudio | PosiciÛn y tamaÒo, propiedad 35 activa | PNG propios |
| HLD / Disco | PosiciÛn y tamaÒo, propiedad 35 activa | Preinstalados de PIM |
| HLE / Artista | Flujo vertical, portada primero | PNG propios |
| HLF / Radio | Flujo vertical, portada primero | Preinstalados de PIM |

Los pares aÌslan el origen de los iconos. HLB es la ˙nica descripciÛn externa y usa el mismo alias de RAM que la prueba mixta. El resto de descripciones se leen junto a cada biblioteca.

El nombre del manifiesto es independiente del t√≠tulo del men√∫. Cada ELF guarda estado de demostraci√≥n en su propia biblioteca. Las pistas y el avance son simulados. No hay reloj de reproducci√≥n ni conexi√≥n a un servicio de audio.


## EvoluciÛn en IDEmu

En la primera prueba se mapearon las bibliotecas pero faltaron las entradas en Multimedia. Al regenerar las descripciones con cabecera XML entre comillas dobles, una etiqueta por lÌnea y salto de lÌnea final aparecieron las entradas. TambiÈn se aÒadieron controles de comparaciÛn, por lo que queda sin aislar quÈ detalle de formato fue decisivo.

En la primera versiÛn visible de Portada, el HMI dibujÛ la barra, tres textos, progreso y un botÛn. La imagen al final del flujo quedÛ recortada. La selecciÛn central cambiÛ Reproducir a Pausa y la inferior cambiÛ Horizonte / Vega Norte / Costa azul a Kilometro cero / Nadia Sol / Asfalto. El indicador pasÛ de 32 a 0. La siguiente serie coloca primero la imagen.

## Recursos gr√°ficos y l√≠mites de la ABI

El script genera el PNG RGB de portada de 160 √ó 160 y cuatro PNG RGBA de 40 √ó 40 para anterior, reproducir, pausa y siguiente. Se incorporan como arrays constantes en cada ELF que los necesita. La variante con im√°genes propias convierte los modelos de barra 120, 121 y 122 en `raImageModel`. El modelo 106 recibe la ilustraci√≥n. El cambio entre reproducir y pausa reutiliza el modelo 121.

Se contrastaron los imports de las aplicaciones con las bibliotecas SH4 de la extracci√≥n local. En libCoreFramework.A.so el constructor `_ZN3bmw5ImageC1EPKhj` recibe datos y longitud. En libAppFramework.A.so se usan `_ZN3bmw9PluginApp11updateModelEjRKNS_5ImageE` y `_ZN3bmw9PluginApp11updateModelEji`. No se publica el objeto BMW en el SDK. La reserva de 128 bytes para la clase privada es experimental. La prueba mantiene una portada y hasta cuatro iconos en memoria durante la vida del proceso. Falta resolver su destrucci√≥n antes de ofrecer una API para im√°genes arbitrarias o car√°tulas cambiantes.

La primera variante con propiedad 3 a false ocult√≥ las im√°genes y textos correspondientes. Los botones de la barra s√≠ mostraron los PNG propios. En la variante final se pide true. La posici√≥n solicitada por cada XML se debe comparar con la salida real. El generador comprueba referencias de acciones y modelos, permite repetir IDs de propiedades en controles distintos y registra el hash de cada fichero en `sha256.json`.


## Resultado final en IDEmu

Los 18 ficheros de la imagen de prueba coincidieron con el recibo del ZIP. En Sonora se vio la portada completa a la izquierda, tres l√≠neas a la derecha y una barra de progreso debajo de ellas. El HMI respet√≥ la separaci√≥n de columnas solicitada mediante las propiedades 20 y 21. Las propiedades 9 y 10 se enviaron como dimensiones del control. La imagen de 160 p√≠xeles conserv√≥ su tama√±o dentro del espacio solicitado de 240. La propiedad 3 activa hizo visibles los componentes.

Se observ√≥ el cambio del icono central al pulsar reproducir, la etiqueta Pausa y, al pasar a la pista siguiente, Kilometro cero / Nadia Sol / Asfalto con el indicador vac√≠o. Las actualizaciones de modelos se dibujan por separado y pueden aparecer estados intermedios. El icono enfocado se ve oscuro sobre el fondo gris. En Portada se comprob√≥ tambi√©n la distribuci√≥n con el XML externo en RAM y los iconos de PIM. No se verific√≥ individualmente cada una de las otras cuatro variantes.

La portada es com√∫n a las tres pistas. Esto demuestra presentaci√≥n de PNG y sustituci√≥n de iconos en la aplicaci√≥n BMW experimental. No demuestra reproducci√≥n, registro en caliente, integraci√≥n en la API p√∫blica de CFW ni funcionamiento en veh√≠culo.
