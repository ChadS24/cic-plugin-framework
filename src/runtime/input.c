#include "runtime/input.h"
int cf_input_key(uint32_t packed,uint32_t released,uint32_t longpress,CicFwKeyEventV1 *out)
{
    uint32_t key=packed&65535u,steps=packed>>16;
    if (!out || released>1u || longpress>1u || (released && longpress)) return 0;
    if (key!=CICFW_KEY_BACK && (key<CICFW_KEY_PUSH || key>CICFW_KEY_CCW)) return 0;
    if ((key==CICFW_KEY_CW || key==CICFW_KEY_CCW) && !steps) return 0;
    out->struct_size=sizeof *out; out->key=key;
    out->steps=(key==CICFW_KEY_CW || key==CICFW_KEY_CCW)?steps:1u;
    out->pressed=!released;
    return 1;
}
