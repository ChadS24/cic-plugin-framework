# LVGL proporcionado por CFW

## Objetivo y alcance

CFW proporciona una biblioteca LVGL lista para usar y un SDK público coherente.
Los plugins compilan su interfaz, sin descargar ni compilar el código de LVGL.
N57 es el primer consumidor. La instalación de CFW y N57 continúa separada.

## Enfoques

- **Biblioteca compartida de CFW (elegido por la petición):** una compilación de
  LVGL, cabeceras y configuración públicas. Cada renderer usa esa biblioteca;
  cada proceso conserva su propio estado LVGL. Requiere fijar su ABI/configuración.
- Biblioteca estática en el SDK: evita recompilar LVGL en cada proyecto, pero
  incorpora otra copia del motor a cada plugin. No cumple el reparto solicitado.
- Servicio gráfico con widgets remotos: exige otro protocolo y cambia el modelo
  de programación de la interfaz. Fuera del alcance de esta migración.

## Contrato propuesto

- Mantener LVGL 8.3.11, revisión upstream ya fijada por CFW y N57.
- CFW construye y distribuye una biblioteca compartida con SONAME versionado,
  `libcicfw-lvgl8.so.1`, en `/mnt/hbdebug/cicfw/` (HDD).
- SDK exportable con cabeceras LVGL, `lv_conf.h`, biblioteca de enlace SH4,
  licencia y manifiesto de versión/configuración con hashes. Un consumidor no
  accede a fuentes privadas ni al árbol de dependencias del build de CFW.
- Configuración común BGRA/32 bits, memoria estándar y fuentes Montserrat
  14/20/28/40/48 requeridas por las interfaces actuales. La aplicación puede
  definir estilos, elegir fuentes y ajustar sus temporizadores en ejecución.
- El renderer enlaza con la biblioteca compartida y una ruta de búsqueda
  explícita al directorio CFW. No depender del entorno de la consola.
- N57 comprueba el contrato de versión/configuración antes de crear objetos.
  Si falta la biblioteca o no corresponde al SDK, la sesión termina con un
  error comprensible y devuelve el control a CFW.
- No se cargan LVGL ni objetos gráficos en HmiMain. El módulo native de N57
  sigue siendo el adaptador de menú/eventos; LVGL vive en su proceso renderer.
- `libcicfw-gfx.so` mantiene el contrato de presentación de píxeles y overlay.
  CFW sigue admitiendo renderizadores que no utilicen LVGL.
- La demo/splash autónoma de instalación puede conservar su LVGL integrado:
  debe poder mostrar progreso antes de instalar la biblioteca en el HDD.
- Actualización compatible dentro del mismo SONAME; un cambio incompatible
  exige otro SONAME/contrato. No sustituir bibliotecas mapeadas en procesos vivos.

## Cambios concretos

1. CFW: build LVGL compartido y SDK, validación ELF, empaquetado USB/HDD,
   instalación/desinstalación y documentación del contrato.
2. N57: consumir el SDK público de LVGL de CFW, retirar descarga/compilación y
   configuración LVGL propias; actualizar lock, comprobación y recibo de paquete.
3. Pruebas: contrato ausente/incompatible, dependencia dinámica SH4 y ausencia de
   definiciones LVGL en el renderer N57; probar la UI host contra la biblioteca
   compartida equivalente y las regresiones existentes.

## Aceptación y límites

- CFW empaqueta la biblioteca real y un SDK reutilizable.
- N57 compila únicamente sus fuentes; su paquete no contiene el motor LVGL.
- N57 conserva las seis pantallas y el control iDrive existente.
- ZIP independientes de framework y plugin, recibos y dependencias verificados.
- La validación host/build no implica funcionamiento confirmado en el coche.
- Esta tarea no modifica diagnosis, permisos de perfiles ni instala en el coche.
- No actualizar E: ni hacer push como consecuencia implícita de este diseño.

## Estado

Diseño aprobado por el usuario en chat el 2026-12-04; implementado y validado en host/SH4; vehículo pendiente.
