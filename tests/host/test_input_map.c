#include "bootstrap/input_map.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static unsigned char nodes[32][12+sizeof(void *)],containers[32][8];
static unsigned types[32],present[32];
static const unsigned char *lookup(const void *m,const unsigned *key,unsigned *hash)
{ (void)m; *hash=0; return *key<32 && present[*key] ? nodes[*key]:0; }
static unsigned type(const void *v)
{
    unsigned i; for(i=0;i<32;++i) if(v==nodes[i]+12) return types[i];
    return 0;
}
static void put(unsigned field,unsigned typ,unsigned value)
{
    const unsigned char *p=containers[field];
    present[field]=1; types[field]=typ;
    memcpy(nodes[field]+12,&p,sizeof p); memcpy(containers[field]+4,&value,4);
}
int main(void)
{
    CfInputMapOps ops={lookup,type}; CicFwKeyEventV1 k; unsigned visible=7;
    put(11,16,(2u<<16)|13u); put(12,19,0); put(13,19,0);
    assert(cf_input_map_key(&ops,nodes,&k)==1 && k.steps==2 && k.pressed==1);
    put(12,19,1); assert(cf_input_map_key(&ops,nodes,&k)==1 && !k.pressed);
    types[11]=19; assert(cf_input_map_key(&ops,nodes,&k)==0);
    types[11]=16; present[13]=0; assert(cf_input_map_key(&ops,nodes,&k)==0);
    put(4,19,1); assert(cf_input_map_focus(&ops,nodes,&visible)==1 && visible==1);
    put(4,19,0); assert(cf_input_map_focus(&ops,nodes,&visible)==1 && visible==0);
    put(4,16,1); assert(cf_input_map_focus(&ops,nodes,&visible)==1 && visible==1);
    put(4,16,0); assert(cf_input_map_focus(&ops,nodes,&visible)==1 && visible==0);
    put(4,17,1); assert(cf_input_map_focus(&ops,nodes,&visible)==0);
    put(4,19,8); assert(cf_input_map_focus(&ops,nodes,&visible)==0);
    assert(cf_input_map_focus(&ops,0,&visible)==0);
    put(23,19,1); assert(cf_input_map_visible(&ops,nodes,&visible)==1 && visible==1);
    put(23,19,0); assert(cf_input_map_visible(&ops,nodes,&visible)==1 && visible==0);
    put(23,16,1); assert(cf_input_map_visible(&ops,nodes,&visible)==0);
    put(23,19,5); assert(cf_input_map_visible(&ops,nodes,&visible)==0);
    present[23]=0; assert(cf_input_map_visible(&ops,nodes,&visible)==0);
    assert(cf_input_map_visible(&ops,0,&visible)==0);
    puts("test_input_map OK"); return 0;
}
