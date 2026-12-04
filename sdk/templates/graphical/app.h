#ifndef CFW_APP_H
#define CFW_APP_H
#include <cicfw/ui.h>
int app_init(CicFwUi *ui);
int app_key(const CicFwKeyEventV1 *key);
void app_action(int action);
void app_tick(uint32_t elapsed_ms);
void app_shutdown(void);
#endif
