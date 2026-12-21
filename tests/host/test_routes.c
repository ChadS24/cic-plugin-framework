#include "runtime/menu.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>

int main(void)
{
    CfMenu m;
    CfEntry inst[2], usb[2];
    char rows[12][CF_ROW_MAX];
    CfCmd c;
    memset(&m, 0, sizeof m);
    memset(inst, 0, sizeof inst);
    memset(usb, 0, sizeof usb);
    m.installed = inst;
    m.ninstalled = 2;
    m.usb = usb;
    m.nusb = 2;
    strcpy(inst[0].p.id, "music");
    strcpy(inst[1].p.id, "demo");
    strcpy(inst[1].p.name, "Demo");
    strcpy(usb[0].p.id, "new");
    strcpy(usb[1].p.id, "demo");
    strcpy(usb[1].p.version, "2");
    m.restart = 1;
    m.target = "";
    assert(cf_menu_rows(&m, rows, 12) == 2);
    assert(cf_menu_select(&m, 2).kind == CF_CMD_NONE && m.page == CF_PAGE_APPS);
    m.target = "demo";
    assert(cf_menu_rows(&m, rows, 12) == 1 && strstr(rows[0], "Demo"));
    c = cf_menu_select(&m, 0);
    assert(c.kind == CF_CMD_OPEN && c.index == 1);
    assert(cf_menu_direct(&m).kind == CF_CMD_NONE); /* exec */
    inst[1].p.type = CF_TYPE_NATIVE;
    c = cf_menu_direct(&m);
    assert(c.kind == CF_CMD_OPEN && c.index == 1);
    m.page = CF_PAGE_MODULE;
    assert(cf_menu_direct(&m).kind == CF_CMD_NONE);
    m.page = CF_PAGE_APPS;
    inst[1].p.min_framework = 9;
    assert(cf_menu_direct(&m).kind == CF_CMD_NEEDS_FW);
    assert(cf_menu_select(&m, 0).kind == CF_CMD_NEEDS_FW);
    m.target = "missing";
    assert(cf_menu_select(&m, 0).kind == CF_CMD_NONE);
    m.target = "new";
    assert(cf_menu_direct(&m).kind == CF_CMD_NONE);
    assert(cf_menu_rows(&m, rows, 12) == 1 && strstr(rows[0], "Ajustes"));
    assert(cf_menu_select(&m, 0).kind == CF_CMD_NONE);
    m.busy = 1;
    assert(cf_menu_rows(&m, rows, 12) == 1 && strstr(rows[0], "en curso"));
    assert(cf_menu_select(&m, 0).kind == CF_CMD_NONE);
    m.busy = 0;
    m.target = "@settings";
    assert(cf_menu_rows(&m, rows, 12) == 3 && strstr(rows[0], "Instalar"));
    assert(strstr(rows[2], "desactivados") && cf_menu_select(&m, 2).kind == CF_CMD_LOGGING);
    m.restart = 0; m.logging = 1; m.english = 1;
    assert(cf_menu_rows(&m, rows, 12) == 2 && !strcmp(rows[1], "Logging: On"));
    assert(cf_menu_select(&m, 1).kind == CF_CMD_LOGGING && m.page == CF_PAGE_APPS);
    m.restart = 1; m.english = 0;
    cf_menu_select(&m, 0);
    assert(m.page == CF_PAGE_MANAGE);
    c = cf_menu_select(&m, 0);
    assert(c.kind == CF_CMD_INSTALL && c.index == 0);
    cf_menu_select(&m, 2);
    assert(m.page == CF_PAGE_OPTIONS);
    assert(cf_menu_select(&m, 0).kind == CF_CMD_NEEDS_FW);
    inst[1].p.min_framework = 0;
    assert(cf_menu_select(&m, 0).kind == CF_CMD_OPEN);
    c = cf_menu_select(&m, 1);
    assert(c.kind == CF_CMD_INSTALL && c.index == 1);
    cf_menu_select(&m, 2);
    c = cf_menu_select(&m, 2);
    assert(c.kind == CF_CMD_REMOVE && c.index == 1);
    m.busy = 1;
    assert(cf_menu_select(&m, 1).kind == CF_CMD_NONE);
    m.busy = 0;
    cf_menu_select(&m, 3);
    assert(m.page == CF_PAGE_APPS);
    cf_menu_select(&m, 1);
    assert(m.page == CF_PAGE_RESTART);
    assert(cf_menu_select(&m, 0).kind == CF_CMD_RESTART);
    puts("routes OK");
    return 0;
}
