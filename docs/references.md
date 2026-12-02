# Referencias y límites de reutilización

- [NBT EVO Toolkit](https://github.com/vandelayautollc/nbt-evo-toolkit): guía de organización SDK, documentación y ejemplos.
- [SDK RA plugins](https://github.com/vandelayautollc/nbt-evo-toolkit/tree/main/capabilities/plugins).
- [Runtime NBT](https://github.com/vandelayautollc/nbt-evo-toolkit/blob/main/capabilities/plugins/docs/06-runtime-api-reference.md).
- [Manifiesto NBT](https://github.com/vandelayautollc/nbt-evo-toolkit/blob/main/capabilities/plugins/docs/02-manifest-format.md).
- [iDriveDeck](https://github.com/inotbarnacle/iDriveDeck): referencia de aplicaciones futuras.
- [IDEmu issue #5](https://github.com/herrbimmer/IDEmu/issues/5): apps propias en CIC
  emulado (QEMU SH7785) con LVGL sobre layermanager (`lmgr*`). Solo emulador. Licencia
  PolyForm Noncommercial: referencia de técnica, no copiar código. Ver proyecto gfx LVGL.
- [LVGL](https://github.com/lvgl/lvgl) (MIT): port autónomo fijado en 8.3.11,
  commit `74d0a816a440eea53e030c4f1af842a94f7ce3d3`. Hash en
  `tools/lvgl.lock.json`; licencia upstream incluida en el paquete gfx.
- [EdiabasLib](https://github.com/uholeschak/ediabaslib): referencia para futuro intérprete diagnóstico C++ reducido.

Consultados el 2026-12-02. Solo LVGL está fijado y se descarga para build a la caché
ignorada `out/deps`; no se importa código de los otros proyectos. La revisión,
licencia y atribución de cada nueva dependencia deben fijarse antes de importarla.

| Tema | NBT EVO toolkit | Decisión CIC |
|---|---|---|
| CPU/toolchain | ARM, QNX 6.5 | SH4 LE, herramientas 6.3 existentes |
| pluginAppInfo | descriptor 24 B documentado | layout usado 20 B, create+12/destroy+16 |
| Clase PluginApp | vtable/layout reconstruidos NBT | usar declaración CIC funcional; no trasplantar |
| Carga | directorios y convenciones ID5 | EFS_RO/CFW + runtime HDD |
| Conector | ejemplo Etch | verificar patrón local CIC existente |
| UI dinámica | modelos y propiedades de XML | validar listas CIC; no asumir creación arbitraria |
| Scheduling | post/Runnable NBT | verificar símbolos/ciclo de vida CIC antes de usar |

El toolkit no acredita que un framework multiapp HDD ya exista en CIC. El diseño
del bootstrap, contratos propios y catálogo es una propuesta de este repositorio.
