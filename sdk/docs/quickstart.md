# Primer plugin con el SDK extraído

Empieza por [AGENTS.md](../AGENTS.md). Extrae el SDK completo, conservando su
estructura. No hace falta clonar CFW ni tener las fuentes privadas de otro plugin.

## Herramientas

Necesitas Python 3.10 o posterior con su biblioteca estándar. No instales paquetes Python, Node
ni CMake para seguir este recorrido. El preview necesita GCC de host y las
bibliotecas de la plataforma incluidas en el SDK: Linux o Windows. En Windows usa
un GCC compatible con las bibliotecas Windows del kit; un binario Linux no sirve.
`CFW_HOST_CC` permite seleccionar el compilador host; `CFW_SH4_CC`, el compilador
SH4. Usa rutas a ejecutables, no una cadena de opciones de shell.

Para SH4 necesitas el compilador QNX 6.3 SH little-endian y su sysroot. Configura
`QNX_HOST` con la raíz de herramientas host y `QNX_TARGET` con la raíz del target
de esa instalación, y comprueba que las herramientas del compilador son accesibles.
No apuntes estas variables a la carpeta del SDK CFW ni a un toolchain ARM/NBT.
El SDK CFW no distribuye la instalación QNX ni descarga herramientas por ti.

Ejemplo PowerShell con rutas elegidas por ti:

```powershell
$env:CFW_SDK_DIR = 'C:/desarrollo/CFW SDK'
$env:QNX_HOST = 'C:/QNX630/host/win32/x86'
$env:QNX_TARGET = 'C:/QNX630/target/qnx6'
```

`CFW_SDK_DIR` identifica el SDK al agente y a tus scripts; la CLI encuentra su
propia raíz desde `cfw.py`, nunca desde el checkout ni desde el directorio actual.

## Crear, verificar, construir y entregar

En los comandos siguientes sustituye `SDK` por la carpeta extraída y `PROJECT`
por una carpeta de salida nueva. Son marcadores de ruta, no variables de shell.

```text
python SDK/cfw.py new --id demo --name Demo --output PROJECT
python SDK/cfw.py check --project PROJECT --target host
python SDK/cfw.py build --project PROJECT --target sh4
python SDK/cfw.py preview --project PROJECT
python SDK/cfw.py package --project PROJECT
```

Por ejemplo, una ruta con espacios se escribe como `python "C:/desarrollo/CFW
SDK/cfw.py" check --project "C:/desarrollo/Mi plugin" --target host`.
`new` valida ID, nombre y destino; no sobrescribe un proyecto existente.
El nombre admite como máximo 31 bytes UTF-8 y la versión 15 caracteres seguros,
igual que el instalador CFW; la CLI vuelve a comprobar los metadatos editados.
Si ya existe, conserva sus cambios y utiliza otra salida para generar una base.

Abre el `AGENTS.md` del proyecto. Conserva su `sdk.lock.json`; edita `app.c` y
`app.h` para crear la interfaz, y `plugin.ini` para sus metadatos. La plantilla
ya suministra el adaptador native, renderer, transporte y recuperación.

El ejemplo utiliza datos demo y enseña marco/estado, menú, pestañas, confirmación,
tarjeta e indicador. Empieza modificando sus textos y datos; revisa las
[recetas](components.md) y el [ciclo de vida](lifecycle.md) antes de añadir trabajo
asíncrono. Tras cada cambio ejecuta check y preview; antes de entregar construye
SH4 y empaqueta. El ejecutable host queda en `build/host/preview` (con `.exe` en
Windows); SH4 genera `build/sh4/module.so`, `renderer`, `recovery` y
`provenance.json`. Las capturas son `preview/800x480.png` y `preview/1280x480.png`;
la entrega es `dist/<id>.zip` con `dist/receipt.json`. Estas rutas son relativas
al proyecto. Conserva capturas, resultados y recibo junto a la entrega.

Si falla un paso, consulta [errores habituales](packaging-recovery.md); no copies
bibliotecas de otro SDK para continuar. La instalación física requiere una tarea
separada y explícitamente autorizada.
