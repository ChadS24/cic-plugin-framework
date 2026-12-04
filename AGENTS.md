# Reglas del proyecto

- Leer README y diseño antes de implementar. Distinguir capacidades host/SH4 de las probadas en vehículo.
- Usar ABI CIC SH4 documentada aquí y contrastarla con sus fuentes; no copiar layouts ARM de NBT.
- No modificar cic-aa-plugin ni su instalación para desarrollar este framework.
- No afirmar compatibilidad en vehículo por superar un build o pruebas de host.
- El cargador de flash no incorpora diagnóstico, gráficos, catálogo de módulos ni PRG.
- No pasar STL, excepciones, objetos BMW ni propiedad de memoria C++ por la API pública.
- No descargar bibliotecas mientras haya callbacks, tareas o instancias que las referencien.
- Las llamadas HMI se ejecutan en el hilo HMI validado; diagnóstico y E/S bloqueante van fuera.
- No incluir firmware, PRG, credenciales ni claves del usuario en Git.
- No desplegar al vehículo como parte de una compilación. Emitir paquetes y recibos revisables.
- Cada cambio de código actualiza en el mismo commit: tabla de estado del README,
  checkboxes del plan, contratos si cambia una firma y validación si cambia una puerta.
- Mantener `reserved.h` y `CFW.xml` sincronizados (build.py lo verifica).

## SDK y plugins desarrollados por agentes

- Para crear una app, usar el SDK exportado `out/CFW-sdk.zip` y comenzar por su
  `AGENTS.md`; incluye herramientas, plantilla completa y guías. El plugin no
  necesita el checkout de CFW ni fuentes del motor LVGL.
- Fuentes del kit: `sdk/`; API pública: `include/cicfw/`. Las rutas de documentación
  del kit se resuelven dentro del SDK extraído. Mantenimiento: `docs/sdk/agent-sdk.md`.
- Las apps editan sus callbacks/contenido; componentes UI son propiedad de CFW.
  UI/LVGL solo en renderers, nunca en el adaptador native ni en el recuperador.
- Cambios del kit requieren regenerar el SDK, verificar su manifiesto completo,
  crear un proyecto nuevo fuera del checkout y probar los comandos documentados.
- No eludir el pin de un proyecto editando su lock: usar su SDK exacto o realizar
  una actualización explícita y verificable. Nunca sobrescribir un proyecto generado.
