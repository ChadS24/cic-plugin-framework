# Entrega, integridad y recuperación

```text
python SDK/cfw.py package --project PROJECT
```

Ejecuta antes check, preview y build SH4 como indica [la guía de pruebas](build-preview.md).
La salida `dist/<id>.zip` contiene `plugins/<id>/` y se acompaña de
`dist/receipt.json`, el recibo de hashes. Ambas rutas son relativas al proyecto.
Conserva ZIP, recibo y evidencias de prueba. El SDK y el framework se distribuyen
por separado del plugin; no añadas al ZIP bibliotecas privadas BMW, firmware,
PRG, credenciales ni claves.

Declara `min_framework=4` si la app usa `host->spawn_logged`. El framework
captura la salida de esos procesos y los mensajes de `host->log` en el mismo
`logs/<id>/plugin.log`. Comprueba `struct_size` antes de leer el callback.

## Qué fija cada manifiesto

| Archivo | Responsabilidad |
|---|---|
| `SDK/sdk.json` | Inventario y hashes del SDK completo, excepto el propio manifiesto |
| `PROJECT/sdk.lock.json` | Fija el SHA256 de `sdk.json` usado por ese proyecto |
| `SDK/lvgl-sdk.json` | Inventario gráfico de cabeceras y bibliotecas LVGL |
| `PROJECT/plugin.ini` | Identidad, metadatos y archivos del plugin según el esquema suministrado |
| Recibo de paquete | Hashes de la entrega construida |

Los hashes detectan cambios respecto al kit fijado; conserva también la
procedencia del ZIP del SDK. No mezcles cabeceras y bibliotecas de exportaciones
distintas, aunque coincidan sus nombres. El contrato UI incorpora el contrato
LVGL. Una incompatibilidad debe impedir crear UI, no silenciarse.

## Errores habituales

| Síntoma | Acción concreta |
|---|---|
| `new` rechaza el destino | Usa un directorio nuevo; no borres un proyecto con trabajo para regenerarlo |
| ID/nombre inválido | Corrige los metadatos con las reglas que informa la CLI; conserva el ID entre entregas del mismo plugin |
| Falla integridad o lock | Restaura el SDK exacto desde su distribución íntegra; si buscas migrar, revisa el cambio de versión y genera una base aparte |
| Falta Python o GCC | Instala/configura la herramienta del destino; no añadas dependencias Python para resolverlo |
| Falta biblioteca host | Usa una exportación con bibliotecas de tu plataforma; una `.so` Linux no sustituye una DLL Windows |
| No encuentra QNX/compiler | Revisa `QNX_HOST`, `QNX_TARGET`, herramientas SH4 y sysroot; ejecuta `check --target sh4` |
| Cabecera compila pero falla contrato | Revisa conjunto de headers/bibliotecas/runtime; no modifiques el contrato ni el SONAME para forzar la carga |
| ZIP rechazado por arquitectura/imports | Reconstruye SH4, revisa destino y dependencias; no empaquetes el ejecutable host |
| Preview correcto pero cierre/foco falla | Revisa infraestructura y prueba muerte/ocultación; no atribuyas el fallo al dato de una tarjeta sin evidencia |
| Dato ausente aparece como cero | Propaga la validez hasta `cicfw_ui_card_set` o `cicfw_ui_gauge_set` |

Ante un error conserva comando, mensaje completo, plataforma, SDK fijado y cambio
mínimo que lo reproduce. No publiques registros que contengan información privada.
Vuelve a ejecutar el paso fallido después de corregir la causa y registra la nueva
evidencia; una explicación plausible no sustituye una ejecución correcta.

## Entrega revisable

Comprueba que el ZIP solo contiene archivos previstos para el plugin y que el
recibo corresponde a esa compilación. Adjunta instrucciones para revisar su
contenido y las limitaciones conocidas. No copies a USB físico ni instales en
HDD, flash o vehículo durante `build`, `preview` o `package`. Una instalación
requiere una instrucción separada del usuario y su procedimiento concreto.

## Limitación menor conocida

Si se vuelve a abrir la app justo mientras termina el renderer de la apertura
anterior, esa petición puede perderse. Repetir la apertura una vez terminado el
cierre. No afecta al retorno normal de foco; esta ventana queda pendiente de una
mejora específica del adaptador, con su prueba de sesiones superpuestas.
