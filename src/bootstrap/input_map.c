#include "bootstrap/input_map.h"
#include <string.h>
static int value(const CfInputMapOps *ops,const void *map,unsigned key,unsigned expected,uint32_t *out)
{
    unsigned hash=0;
    const unsigned char *node,*container;
    if (!ops || !map || !ops->lookup || !ops->type) return 0;
    node=ops->lookup(map,&key,&hash);
    if (!node) return 0;
    memcpy(&container,node+12,sizeof container);
    if (!container || ops->type(node+12)!=expected) return 0;
    if (expected==19) *out=container[4];
    else memcpy(out,container+4,sizeof *out);
    return 1;
}
int cf_input_map_key(const CfInputMapOps *ops,const void *map,CicFwKeyEventV1 *out)
{
    uint32_t key,released,longpress;
    return value(ops,map,11,16,&key) && value(ops,map,12,19,&released) &&
        value(ops,map,13,19,&longpress) && cf_input_key(key,released,longpress,out);
}
int cf_input_map_focus(const CfInputMapOps *ops,const void *map,unsigned *visible)
{
    uint32_t v;
    /* Factory onTUIFocusEvent reads field4 through the uint32 getter
     * (0x08e2f286 -> 0x08e329a4); some event producers use bool instead. */
    if (!visible || (!value(ops,map,4,16,&v) && !value(ops,map,4,19,&v)) || v>1u) return 0;
    *visible=v; return 1;
}
int cf_input_map_visible(const CfInputMapOps *ops,const void *map,unsigned *visible)
{
    uint32_t v;
    /* CAbstractContainer::onContainerVisible: field 23 is a bool (type 19). It is also
     * emitted when the focus event is withheld (car AA 2026-12-18: phone call). */
    if (!visible || !value(ops,map,23,19,&v) || v>1u) return 0;
    *visible=v; return 1;
}
