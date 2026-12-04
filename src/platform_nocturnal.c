/**
 * platform_nocturnal.c — Драйверный слой под NocturnalRTOS (HC-FreeRTOS / B210)
 * Включает вывод RGB565 во фреймбуфер, опрос кнопок, АЦП батареи и FatFS.
 */
#include "platform_hal.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#ifdef TARGET_NOCTURNAL_RTOS
/* Заголовки из NocturnalRTOS / HC-FreeRTOS SDK */
#include <kernel/io.h>
#include <kernel/delay.h>
#include <FreeRTOS.h>
#include <task.h>
#include <ff.h>

/* Прототипы видеодрайвера и GPIO из SDK (уточняются по версии манифеста) */
extern uint16_t *hc_fb_get_ptr(void);
extern void      hc_fb_flush(int x1, int y1, int x2, int y2);
extern uint32_t  hc_keypad_poll(void);
extern int       hc_adc_read_battery_mv(void);
#endif

void hal_init(void) {
#ifdef TARGET_NOCTURNAL_RTOS
    hal_log("[HAL] NocturnalRTOS B210 init (320x240 RGB565)\n");
#endif
}

void hal_fb_flush(int16_t x1, int16_t y1, int16_t x2, int16_t y2, const uint16_t *rgb565) {
#ifdef TARGET_NOCTURNAL_RTOS
    uint16_t *fb = hc_fb_get_ptr();
    if (!fb || !rgb565) return;
    int16_t w = (int16_t)(x2 - x1 + 1);
    for (int16_t y = y1; y <= y2; y++) {
        memcpy(&fb[y * SCREEN_W + x1], rgb565, (size_t)w * sizeof(uint16_t));
        rgb565 += w;
    }
    hc_fb_flush(x1, y1, x2, y2);
#else
    (void)x1; (void)y1; (void)x2; (void)y2; (void)rgb565;
#endif
}

uint32_t hal_read_buttons(void) {
#ifdef TARGET_NOCTURNAL_RTOS
    return hc_keypad_poll();
#else
    return 0;
#endif
}

uint32_t hal_tick_ms(void) {
#ifdef TARGET_NOCTURNAL_RTOS
    return (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
#else
    static uint32_t fake_tick = 0;
    fake_tick += 16;
    return fake_tick;
#endif
}

void hal_sleep_ms(uint32_t ms) {
#ifdef TARGET_NOCTURNAL_RTOS
    vTaskDelay(pdMS_TO_TICKS(ms));
#else
    (void)ms;
#endif
}

int hal_battery_mv(void) {
#ifdef TARGET_NOCTURNAL_RTOS
    return hc_adc_read_battery_mv();
#else
    return 3850;
#endif
}

int hal_battery_percent(void) {
    int mv = hal_battery_mv();
    if (mv <= 3400) return 5;
    if (mv >= 4150) return 100;
    return ((mv - 3400) * 100) / (4150 - 3400);
}

void hal_log(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
}

int hal_fs_list(const char *path, hal_dir_entry_t *out, int max_items) {
#ifdef TARGET_NOCTURNAL_RTOS
    DIR dir;
    FILINFO fno;
    int count = 0;
    if (f_opendir(&dir, path ? path : "/") != FR_OK) return -1;
    while (count < max_items && f_readdir(&dir, &fno) == FR_OK && fno.fname[0] != '\0') {
        strncpy(out[count].name, fno.fname, sizeof(out[count].name) - 1);
        out[count].name[sizeof(out[count].name) - 1] = '\0';
        out[count].size = (uint32_t)fno.fsize;
        out[count].is_dir = (fno.fattrib & AM_DIR) ? 1 : 0;
        count++;
    }
    f_closedir(&dir);
    return count;
#else
    (void)path;
    if (max_items >= 3) {
        strcpy(out[0].name, "ROMS");      out[0].is_dir = 1; out[0].size = 0;
        strcpy(out[1].name, "notes.txt"); out[1].is_dir = 0; out[1].size = 128;
        strcpy(out[2].name, "log.txt");   out[2].is_dir = 0; out[2].size = 4096;
        return 3;
    }
    return 0;
#endif
}

int hal_fs_read_text(const char *path, char *buf, int max_len) {
#ifdef TARGET_NOCTURNAL_RTOS
    FIL f;
    UINT br = 0;
    if (f_open(&f, path, FA_READ) != FR_OK) return -1;
    f_read(&f, buf, (UINT)(max_len - 1), &br);
    buf[br] = '\0';
    f_close(&f);
    return (int)br;
#else
    (void)path;
    if (max_len > 32) {
        strcpy(buf, "Welcome to NocturnalOS Mini-PC!\n");
        return (int)strlen(buf);
    }
    return 0;
#endif
}

int hal_fs_write_text(const char *path, const char *buf, int len) {
#ifdef TARGET_NOCTURNAL_RTOS
    FIL f;
    UINT bw = 0;
    if (f_open(&f, path, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK) return -1;
    f_write(&f, buf, (UINT)len, &bw);
    f_close(&f);
    return (int)bw;
#else
    (void)path; (void)buf;
    return len;
#endif
}
