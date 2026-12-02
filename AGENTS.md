# Reglas del proyecto

- Leer README y diseño antes de implementar. Este repositorio comienza como diseño.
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
