# LVGL compartido de CFW 0.7

CFW construye LVGL 8.3.11 y lo instala en HDD como
`/mnt/hbdebug/cicfw/libcicfw-lvgl8.so.1`. Los plugins compilan su interfaz usando
`out/sdk/include` y enlazan contra `out/sdk/lib/sh4/libcicfw-lvgl8.so.1` con RPATH
`/mnt/hbdebug/cicfw`. No compilan el motor LVGL.

SDK independiente: `out/CFW-lvgl-sdk.zip`, con cabeceras, biblioteca real SH4,
licencia y `lvgl-sdk.json` (revisión CFW, contrato, hashes). Generar host con
`python tools/build_lvgl.py --host`; generar SH4 y USB con `python tools/build.py`.
El SDK conserva bibliotecas host ya generadas en `lib/windows` o `lib/linux`.
El build del consumidor valida el manifiesto y fija la revisión CFW.

Incluir `<lvgl/lvgl.h>` y `<cicfw/lvgl.h>`, con `LV_CONF_INCLUDE_SIMPLE`.
Antes de `lv_init`, comparar `cicfw_lvgl_contract()` con
`CICFW_LVGL_CONTRACT`. Un cambio incompatible requiere otro SONAME. Esta versión
fija la revisión LVGL y el hash de `lv_conf.h` en el contrato; cambiar configuración
exige actualizar también el SDK y los consumidores.

Configuración común: color 32 bits, malloc/free/realloc, fuentes Montserrat
14/20/28/40/48 y tema básico. La UI, estilos y lógica pertenecen al plugin.
Cada proceso renderer tiene su propio estado LVGL y llama a LVGL desde un hilo.
No pasar objetos LVGL por la ABI de módulos ni cargar esta biblioteca en HmiMain.

El proveedor `libcicfw-gfx.so` conserva el acceso a GF/layermanager y los píxeles;
también puede usarse sin LVGL. La demo y el splash autónomo conservan su motor
integrado para funcionar antes de instalar la biblioteca compartida.

Pruebas host y SH4 no acreditan el cargador dinámico ni el mando en el CIC real.

Para crear plugins con agentes, usar el kit completo `out/CFW-sdk.zip` y su
`AGENTS.md`. El ZIP LVGL es un artefacto de bajo nivel; ver
[SDK para agentes](agent-sdk.md).
