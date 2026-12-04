# Shared LVGL Implementation Plan

**Goal:** CFW proporciona LVGL compilado y N57 solo compila su interfaz.
**Architecture:** Biblioteca compartida por renderer, SDK público con manifiesto
y contrato de configuración. No cargar LVGL en HmiMain.
**Tech Stack:** LVGL 8.3.11, C, Python, QNX 6.3 SH4 y host GCC.
**Spec:** ../specs/2026-12-04-shared-lvgl-design.md (aprobado en chat).

## Constraints and review focus

Mantener paquetes separados, ABI de módulos existente y splash autónomo.
Comprobar: SDK alterado, biblioteca ausente/incompatible, dependencia ELF/ruta,
actualización/desinstalación y aislamiento de HmiMain.

## Tasks

- [x] CFW: prueba RED de manifiesto/SDK; implementar build compartido y SDK
  exportable. Validar host y SH4, símbolos, SONAME y hashes.
- [x] CFW: regresión RED de instalación/desinstalación de LVGL; integrar USB/HDD,
  versión y documentación. Verificar suite host y build completo.
- [x] N57: regresión RED de SDK alterado y compilación sin fuentes LVGL;
  consumir SDK compartido, contrato, enlace y recibo. Verificar UI real host,
  ELF SH4, paquetes y regresiones existentes.
- [x] Revisión independiente del cambio completo y correcciones verificadas.

## Execution ledger

- Base CFW: a5725cb; base N57: bdb560f. Referencias remotas actualizadas.
- Se reutilizan checkouts limpios en ramas feature/shared-lvgl; sin worktrees nuevos.
- Pre-flight: CFW produce include/lib/lvgl-sdk.json; N57 consume exactamente ese
  SDK, su revisión y contrato. El pin final se fija tras el commit CFW.
- Ruling: mantener autostart, diagnosis y política de reinicio actuales fuera de
  esta migración; cambiar solo dependencias gráficas y su instalación.

- Task 1/2: SDK/instalador RED→GREEN; CFW host suite y build SH4 completos OK.
- Revisión independiente: cuatro hallazgos importantes. Corregidos con regresiones:
  invalidación de otras plataformas; inventario SDK completo/huella fijada;
  código 78 conservado; recuperación separada sin LVGL. Linux final en curso.
- Ruling: el enlazador SH antiguo emite R_SH_COPY de descriptores pequeños de
  fuentes incluso con PIC. Se admiten solo símbolos cubiertos por esa relocación;
  el verificador rechaza motor integrado y exige NEEDED/RPATH de CFW.
- Ruling: la suite completa existente usa declaraciones POSIX sin activar macros
  bajo C99 estricto en algunos tests host. Se mantiene la suite Windows completa y
  la suite de integración POSIX/Linux, además de UI compartida, sin ampliar esta
  tarea a corregir la portabilidad de tests ajenos a la migración.

- Final review: cuatro hallazgos importantes corregidos. Regresiones observadas
  fallar antes y pasar después; suite CFW host verde, N57 Windows 29 PASS/8 POSIX
  omitidas, Linux 8/8 PASS y 6/6 build PASS. UI 800/1280 con biblioteca compartida.
- No hay hallazgos menores aplazados de la revisión. Cargador QNX/coche pendiente.

- Task 3: build SH4 final (cinco binarios, incluido n57-restore) y verificación
  ELF dinámica correctos; fijación de revisión/recibos finales en progreso N57.
