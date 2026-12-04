#ifndef CFW_TRANSPORT_H
#define CFW_TRANSPORT_H
#include <cicfw/module.h>
#define CFW_MSG_KEY 1u
#define CFW_MSG_VISIBLE 2u
#define CFW_MSG_STOP 3u
#define CFW_MSG_EXIT 4u
#define CFW_MSG_READY 5u
typedef struct CfwMessage {
    uint32_t kind;
    uint32_t visible;
    CicFwKeyEventV1 key;
} CfwMessage;
#endif
