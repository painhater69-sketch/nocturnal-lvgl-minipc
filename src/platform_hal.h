#ifndef PLATFORM_HAL_H
#define PLATFORM_HAL_H

#include <stdint.h>
#include <stddef.h>

#define SCREEN_W 320
#define SCREEN_H 240

/* Битовые маски кнопок SF2000 / GB300 */
#define HAL_BTN_UP     (1U << 0)
#define HAL_BTN_DOWN   (1U << 1)
#define HAL_BTN_LEFT   (1U << 2)
#define HAL_BTN_RIGHT  (1U << 3)
#define HAL_BTN_A      (1U << 4)
#define HAL_BTN_B      (1U << 5)
#define HAL_BTN_X      (1U << 6)
#define HAL_BTN_Y      (1U << 7)
#define HAL_BTN_L      (1U << 8)
#define HAL_BTN_R      (1U << 9)
#define HAL_BTN_START  (1U << 10)
#define HAL_BTN_SELECT (1U << 11)

typedef struct {
    char name[64];
    uint32_t size;
    uint8_t is_dir;
} hal_dir_entry_t;

void     hal_init(void);
void     hal_fb_flush(int16_t x1, int16_t y1, int16_t x2, int16_t y2, const uint16_t *rgb565);
uint32_t hal_read_buttons(void);
uint32_t hal_tick_ms(void);
void     hal_sleep_ms(uint32_t ms);
int      hal_battery_mv(void);
int      hal_battery_percent(void);
void     hal_log(const char *fmt, ...);

/* Файловая система (FatFS на NocturnalRTOS / POSIX на хосте) */
int      hal_fs_list(const char *path, hal_dir_entry_t *out, int max_items);
int      hal_fs_read_text(const char *path, char *buf, int max_len);
int      hal_fs_write_text(const char *path, const char *buf, int len);

#endif /* PLATFORM_HAL_H */
