# CIC Plugin Framework

Framework autónomo de aplicaciones para BMW CIC HIGH, QNX 6.3.x / SH4 little-endian.

**Estado: bootstrap y runtime de prueba compilan (Tarea 1, build + tests host); sin pruebas en vehículo.**

Una instalación pequeña y estable en flash conecta el HMI original con un runtime
actualizable desde el HDD. Las aplicaciones y servicios residen íntegramente en HDD.
No requiere teléfono, PC ni servidor externo durante su funcionamiento.

## Lectura

- [Diseño y decisiones](docs/superpowers/specs/2026-12-02-cic-framework-design.md)
- [ABI CIC y procedencia](docs/abi/cic-sh4.md)
- [Comparación con el plugin funcional](docs/plugin-comparison.md)
- [Contratos del framework](docs/sdk/contracts.md)
- [Despliegue y recuperación](docs/deployment.md)
- [Validación y límites](docs/validation.md)
- [Referencias NBT y diferencias](docs/references.md)
- [Orden de implementación](docs/superpowers/plans/2026-12-02-cic-framework.md)

El SDK público será una API C versionada; las implementaciones podrán escribirse en
C++ compatible con el compilador SH4 existente. Los objetos internos de BMW quedan
encapsulados en el adaptador CIC. EDIABAS será un servicio opcional independiente.

El objetivo inicial de flash es **16 KiB como máximo para todo el paquete instalado**,
incluyendo manifiesto, XML y ELF stripped. Es un presupuesto de diseño, no una medida
conseguida. Debe medirse también la ocupación real del sistema de archivos.

Esta entrega solo contiene documentación. La distribución, las licencias del código
propio y las atribuciones se fijarán antes de incorporar código de otros proyectos.
