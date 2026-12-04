#ifndef CICFW_INPUT_H
#define CICFW_INPUT_H
#include "cicfw/module.h"
/* Native TerminalUI fields 11/12/13; release flag is inverted per factory consumer. */
int cf_input_key(uint32_t packed,uint32_t released,uint32_t longpress,CicFwKeyEventV1 *out);
#endif
