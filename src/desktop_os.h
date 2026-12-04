#ifndef DESKTOP_OS_H
#define DESKTOP_OS_H

#include "lvgl.h"

void desktop_os_init(lv_group_t *keypad_group);
void desktop_os_update_status(int pointer_mode, int bat_pct, uint32_t uptime_sec);
void desktop_os_toggle_start_menu(void);

#endif /* DESKTOP_OS_H */
