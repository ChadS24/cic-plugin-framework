#ifndef CICFW_INPUT_MAP_H
#define CICFW_INPUT_MAP_H
#include "runtime/input.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct CfInputMapOps {
    const unsigned char *(*lookup)(const void *,const unsigned *,unsigned *);
    unsigned (*type)(const void *);
} CfInputMapOps;
int cf_input_map_key(const CfInputMapOps *,const void *,CicFwKeyEventV1 *);
int cf_input_map_focus(const CfInputMapOps *,const void *,unsigned *);
#ifdef __cplusplus
}
#endif
#endif
