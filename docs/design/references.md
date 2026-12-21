# References and reuse limits

- [NBT EVO Toolkit](https://github.com/vandelayautollc/nbt-evo-toolkit): guide for SDK organization, documentation and examples.
- [SDK RA plugins](https://github.com/vandelayautollc/nbt-evo-toolkit/tree/main/capabilities/plugins).
- [NBT runtime](https://github.com/vandelayautollc/nbt-evo-toolkit/blob/main/capabilities/plugins/docs/06-runtime-api-reference.md).
- [NBT manifest](https://github.com/vandelayautollc/nbt-evo-toolkit/blob/main/capabilities/plugins/docs/02-manifest-format.md).
- [iDriveDeck](https://github.com/inotbarnacle/iDriveDeck): reference for future applications.
- [IDEmu issue #5](https://github.com/herrbimmer/IDEmu/issues/5): own apps on the emulated
  CIC (QEMU SH7785) with LVGL on top of layermanager (`lmgr*`). Emulator only. PolyForm
  Noncommercial license: technique reference, do not copy code. See the LVGL gfx project.
- [LVGL](https://github.com/lvgl/lvgl) (MIT): standalone port pinned at 8.3.11,
  commit `74d0a816a440eea53e030c4f1af842a94f7ce3d3`. Hash in
  `tools/lvgl.lock.json`; upstream license included in the gfx package.
- [EdiabasLib](https://github.com/uholeschak/ediabaslib): reference for a future reduced C++ diagnostic interpreter.

Consulted on 2026-12-02. Only LVGL is pinned and downloaded for the build into the
ignored cache `out/deps`; no code from the other projects is imported. The revision,
license and attribution of each new dependency must be pinned before importing it.

| Topic | NBT EVO toolkit | CIC decision |
|---|---|---|
| CPU/toolchain | ARM, QNX 6.5 | SH4 LE, existing 6.3 tools |
| pluginAppInfo | documented 24 B descriptor | layout used 20 B, create+12/destroy+16 |
| PluginApp class | vtable/layout reconstructed by NBT | use the functional CIC declaration; do not transplant |
| Loading | ID5 directories and conventions | EFS_RO/CFW + HDD runtime |
| Connector | Etch example | verify the existing local CIC pattern |
| Dynamic UI | XML models and properties | validate CIC lists; do not assume arbitrary creation |
| Scheduling | NBT post/Runnable | verify CIC symbols/lifecycle before using |

The toolkit does not prove that a multi-app HDD framework already exists on the CIC. The
design of the bootstrap, own contracts and catalog is a proposal of this repository.
