/**
 * lv_conf.h — Конфигурация LVGL v8.3 для GB300 / SF2000 (320x240 RGB565)
 */
#if 1
#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

#define LV_COLOR_DEPTH     16
#define LV_COLOR_16_SWAP   0
#define LV_COLOR_SCREEN_TRANSP 0

/* Память LVGL: 512 КБ (из 128 МБ ОЗУ консоли) */
#define LV_MEM_CUSTOM      0
#define LV_MEM_SIZE        (512U * 1024U)
#define LV_MEM_ADR         0

/* Системный тик */
#define LV_DISP_DEF_REFR_PERIOD  16
#define LV_INDEV_DEF_READ_PERIOD 16
#define LV_TICK_CUSTOM     0

#define LV_DPI_DEF         130

/* Шрифты */
#define LV_FONT_MONTSERRAT_12 1
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_DEFAULT       &lv_font_montserrat_12

/* Виджеты для рабочего стола */
#define LV_USE_ARC        1
#define LV_USE_BAR        1
#define LV_USE_BTN        1
#define LV_USE_BTNMATRIX  1
#define LV_USE_CANVAS     0
#define LV_USE_CHECKBOX   1
#define LV_USE_DROPDOWN   1
#define LV_USE_IMG        1
#define LV_USE_LABEL      1
#define LV_USE_LINE       1
#define LV_USE_ROLLER     0
#define LV_USE_SLIDER     1
#define LV_USE_SWITCH     1
#define LV_USE_TEXTAREA   1
#define LV_USE_TABLE      0

/* Продвинутые виджеты */
#define LV_USE_KEYBOARD   1
#define LV_USE_LIST       1
#define LV_USE_MSGBOX     1
#define LV_USE_WIN        1

#define LV_USE_THEME_DEFAULT 1
#define LV_THEME_DEFAULT_DARK 0

#define LV_USE_LOG 0

#endif /* LV_CONF_H */
#endif
