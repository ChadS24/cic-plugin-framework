# Iconos y gráficos de CIC HIGH

Para buscar un dibujo por aspecto, genera la galería local. Para buscar un número desde el repositorio, abre [iconos.csv](iconos.csv). Para elegir dónde usarlo, consulta [componentes y menús](componentes-cic.md).

## Galería sin conexión

Desde la raíz del framework, con Python 3 y una extracción propia que conserve el árbol de Hmi/data/ro, ejecuta en PowerShell

```powershell
python -m pip install "Pillow>=9.1"
python tools/cic_resources.py ../01_extracted/HIGH_EFS/mnt/EFS_RO/Hmi/data/ro
Start-Process out/cic-catalog/index.html
```

El argumento es el directorio que contiene `ResDB.bitmap`. Para comparar versiones usa `--out out/otra-version`. Conserva los XML del mismo software. Si faltan, se pierden referencias aunque se puedan decodificar imágenes. El HTML contiene las miniaturas y funciona sin servidor. Mantén ese archivo local. Solo se versionan los índices y las herramientas.

Busca `57025`, `play` o el identificador hexadecimal. Si no conoces el nombre, filtra por grupo y recorre las páginas. Desde una regla de aplicación puedes saltar a sus iconos activo e inactivo. Los 225 nombres de [la lista editable](../tools/cic_icon_names.txt) se asignaron por inspección visual. Los grupos se estiman por rangos. Un nombre vacío indica que falta clasificar el dibujo. Para añadirlo escribe una línea con ID decimal, espacio y descripción, regenera y revisa el cambio en el CSV.

## Chuleta del reproductor

| Uso visual | imageId |
|---|---|
| Anterior / reproducir / pausa / siguiente | 57015 / 57025 / 57024 / 57022 |
| Retroceso / avance rápido / detener | 57020 / 57021 / 57026 |
| Otra pareja anterior / siguiente | 56609 / 56610 |
| Nota / USB / Bluetooth | 57008 / 57009 / 57006 |
| Artista / lista / buscar | 60508 / 60515 / 60520 |
| Carpeta / disco | 60500 / 60521 |

En `Plugins/PIM/PIM.xml` las líneas 204, 208 y 210 usan reproducir, anterior y siguiente respectivamente. Se repiten en 428/432/434 y 700/704/706. Ojo con 56992 y 56991 de los controles antiguos de 0.8.5, que parecen páginas de libro, y 57350, que representa un contacto. Este inventario conserva el comportamiento existente.

## Del dibujo al botón

En el bloque `models` declara el modelo y en el estado de barra enlázalo a una acción ya declarada. Fragmentos para integrar en secciones distintas del XML de [Sonora](player-lab.md) en su variante con recursos preinstalados.

```xml
<imageIdModel id="120" imageId="57015" preinst="TRUE"/>
```

```xml
<toolbarComponents>
  <button id="20" action="113" model="120"/>
</toolbarComponents>
```

El control 20 invoca 113 y consulta el modelo 120. Solo 57015 identifica el dibujo. Comprueba que los IDs locales estén libres antes de copiar. Para reproducir, `imageId=57025` corresponde a la ficha 2025 y al handle `0x1000DEC1` (268492481). Las reglas pueden almacenar el handle completo, calculado sumando `0x10000000`. No pegues el handle en lugar del ID corto en el modelo.

## Cobertura y trazabilidad

Extracción de referencia con SHA-256 `fc9a4f611c889f53163f005455020e12ce66564fa0f39348b374feaf4a5552e5`. En nueve XML se localizaron 60 usos explícitos de 34 IDs, todos resueltos. El índice busca atributos decimales `imageId`, `iconActiveID`, `iconInactiveID` y `active`/`inactive` de `icon` con comillas dobles en una línea. Cada uso conserva ruta, línea, contexto disponible, atributo y valor original. Una referencia vacía deja abierta la posibilidad de uso desde código, otros paquetes o modelos dinámicos.

El CSV usa UTF-8 y separador de punto y coma. `offset` y `bytes` localizan el bloque almacenado, antes de expandir. `primero` enlaza la primera coincidencia exacta según SHA-256 de ancho, alto, formato y píxeles. Hay 2.821 IDs y 2.707 combinaciones distintas. Conservamos los 114 alias porque el software puede referenciarlos por separado. Incluye fondos y marcos además de iconos.

## Cómo se decodificó esta versión

1. [El lector](../tools/cic_resources.py) reconoce `07 03` y `EF BE AD DE` en el desplazamiento 6. Dos enteros de 32 bits big-endian desde el byte 18 delimitan el índice al final del fichero.
2. El índice y los bloques comprimidos comienzan con longitud expandida little-endian. Se usa NRV2D con bits desde el más significativo y límite local de 8 MiB por bloque. Puntos de análisis de esta compilación en `0x08d53f90` y `0x08d541b4`.
3. Tras el contador little-endian hay 5.642 registros de tres enteros de 32 bits little-endian. La clave combina ID en los 16 bits altos y bandera en los bajos. Le siguen posición y longitud. Bandera 2 indica compresión en 2.820 imágenes y 0 datos directos en una imagen y las fichas.
4. Cada ID alto tiene una ficha en `imageId - 55000` con alto, ancho y formato en `>HHB`. La cabecera de imagen `<2s6HBB` contiene DM, ancho, alto, origen, extremo, formato y subtipo. Se comprueba la concordancia antes de dibujar.
5. Para la vista previa interpretamos el formato 4 como máscara alfa sobre blanco (1.130) y 8 y 9 como BGRA (157 y 1.534). El color de enfoque, el fondo y el escalado final dependen del HMI. Las miniaturas caben en 144 × 110. El CSV conserva dimensiones originales.

Para validar otra extracción compara primero el hash, después los recuentos, los avisos de IDs sin imagen y las referencias de PIM. Revisa visualmente las correspondencias antes de trasladar nombres a otra versión.
