# Componentes CFW y recetas

La autoridad es [cicfw/ui.h](../include/cicfw/ui.h). El ejemplo compilable está en
[templates/graphical/app.c](../templates/graphical/app.c), con sus declaraciones en
[app.h](../templates/graphical/app.h). Genera un proyecto y ejecuta preview para
probar esas recetas juntas. Los fragmentos siguientes se ejecutan dentro de los
callbacks del renderer; no constituyen otro `main` ni crean un segundo contexto.

## Contexto y marco

La infraestructura crea `CicFwUi` mediante `cicfw_ui_create(width, height, title)`
y lo entrega a `app_init(CicFwUi *ui)`. No crees ni destruyas ese contexto desde
la aplicación: el renderer controla su vida. Obtén la pantalla con
`cicfw_ui_screen(ui)` y el contenedor de contenido con `cicfw_ui_content(ui)` si
necesitas objetos LVGL adicionales. Mantén esos objetos dentro del renderer.
Los objetos devueltos pertenecen a la UI y se destruyen con ella. El contexto
requiere LVGL inicializado y display registrado; la plantilla se encarga de ello.

```c
cicfw_ui_status(ui, "Datos de demostracion");
```

## Lista y pestañas

```c
static const char * const items[] = { "Resumen", "Detalle", "Salir" };
static const char * const tabs[] = { "Actual", "Historico" };
cicfw_ui_menu(ui, items, 3);
cicfw_ui_tabs(ui, tabs, 2);
```

Menú y pestañas admiten hasta 32 entradas, copian los textos y reinician su
selección al reemplazar entradas. Devuelven 0 en éxito y -1 con argumentos
inválidos: comprueba ese resultado, como hace la plantilla compilada.
Usa `cicfw_ui_selected(ui)` al recibir `CICFW_UI_ACTIVATE` y
`cicfw_ui_tab(ui)` al recibir `CICFW_UI_TAB`. La selección se limita a los
extremos, sin dar vueltas. Una lista vacía devuelve selección 0 y no activa nada.
No interpretes ese 0 como una fila existente. Giro mueve la selección;
izquierda/derecha permite la navegación de pestañas definida por la biblioteca.

## Tarjeta y dato ausente

```c
lv_obj_t *card;
card = cicfw_ui_card(ui, "Temperatura", "82", "C", 1);
cicfw_ui_card_set(card, "83", "C", 1);
cicfw_ui_card_set(card, "", "C", 0);
```

`valid=0` expresa dato ausente, caducado o no disponible. No conviertas una
lectura inválida en cero. Conserva el puntero solo durante la vida del contexto UI.

## Indicador

```c
lv_obj_t *gauge;
gauge = cicfw_ui_gauge(ui, "Nivel", 0, 100);
cicfw_ui_gauge_set(gauge, 65, 1);
cicfw_ui_gauge_set(gauge, 0, 0);
```

Define un intervalo con mínimo menor que máximo y usa unidades coherentes en los
datos. Actualiza el indicador desde `app_tick`, al aplicar una instantánea nueva;
ningún trabajador debe llamar a esta API.

## Confirmación y vista secundaria

```c
cicfw_ui_confirm(ui, "Confirmar", "Aplicar el cambio local?");
```

La creación del diálogo devuelve 0 en éxito o -1 si falla, y reemplaza un modal
anterior. Comprueba el resultado antes de asumir que está abierto.
El diálogo empieza en Cancelar. Giro/izquierda/derecha eligen y PUSH devuelve
`CICFW_UI_CONFIRM` o `CICFW_UI_CANCEL`. Ejecuta la acción solo tras CONFIRM.
`cicfw_ui_dialog_open(ui)` consulta su estado. BACK lo cancela antes de cerrar
una vista secundaria o solicitar salir.

Marca una vista secundaria con `cicfw_ui_set_secondary(ui, 1)`. La navegación
común devuelve `CICFW_UI_BACK` al cerrarla; restaura entonces el contenido
principal en `app_action`. Sin diálogo ni vista secundaria, BACK devuelve
`CICFW_UI_EXIT`, que atiende la infraestructura de salida.

## Contrato de la aplicación

```c
int app_init(CicFwUi *ui);
int app_key(const CicFwKeyEventV1 *key);
void app_action(int action);
void app_tick(uint32_t elapsed_ms);
void app_shutdown(void);
```

`app_key` devuelve 1 si consume una tecla específica y 0 para navegación común.
BACK siempre pasa a la navegación común. No vuelvas a llamar a `cicfw_ui_key`
desde `app_key`: el renderer ya despacha el evento. `app_action` recibe acciones
comunes; `CICFW_UI_NONE` indica que no hay acción. `app_tick` actualiza datos sin
bloquear. Libera recursos propios en `app_shutdown` antes de destruirse la UI.

La biblioteca publica `cicfw_ui_contract()` y el contrato
`CICFW_UI_CONTRACT` (`"cfw-ui-1:" CICFW_LVGL_CONTRACT`). Comprueba LVGL antes de
crear objetos. Un fallo de contrato requiere un conjunto SDK/runtime compatible;
no se resuelve eliminando la comprobación.
