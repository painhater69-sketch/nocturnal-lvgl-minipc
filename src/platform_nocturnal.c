#include "platform_hal.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdbool.h>

#ifdef TARGET_NOCTURNAL_RTOS
#include <dirent.h>
#include <sys/stat.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <libretro.h>
#include <nocturnal_joypad.h>
#include <helix/nocturnal_paths.h>
#include "../../drivers/sf2000_gfx.h"

#ifdef NOCTURNAL_JOYPAD_POLL
#define CALL_JOYPAD_POLL() NOCTURNAL_JOYPAD_POLL()
#else
#define CALL_JOYPAD_POLL() ((void)0)
#endif

static uint16_t s_canvas_fb[SCREEN_W * SCREEN_H] __attribute__((aligned(32)));
#endif

void hal_init(void) {
#ifdef TARGET_NOCTURNAL_RTOS
    memset(s_canvas_fb, 0, sizeof(s_canvas_fb));
#endif
}

void hal_fb_flush(int16_t x1, int16_t y1, int16_t x2, int16_t y2, const uint16_t *rgb565) {
#ifdef TARGET_NOCTURNAL_RTOS
    if (!rgb565) return;
    if (x1 < 0) x1 = 0;
    if (y1 < 0) y1 = 0;
    if (x2 >= SCREEN_W) x2 = SCREEN_W - 1;
    if (y2 >= SCREEN_H) y2 = SCREEN_H - 1;
    int16_t w = (int16_t)(x2 - x1 + 1);
    for (int16_t y = y1; y <= y2; y++) {
        memcpy(&s_canvas_fb[y * SCREEN_W + x1], rgb565, (size_t)w * sizeof(uint16_t));
        rgb565 += w;
    }
#else
    (void)x1; (void)y1; (void)x2; (void)y2; (void)rgb565;
#endif
}

void hal_fb_present(void) {
#ifdef TARGET_NOCTURNAL_RTOS
    blit_to_screen(s_canvas_fb, SCREEN_W, SCREEN_H, SCREEN_W * sizeof(uint16_t), false, SCALE_STRETCH, false);
#endif
}

uint32_t hal_read_buttons(void) {
#ifdef TARGET_NOCTURNAL_RTOS
    CALL_JOYPAD_POLL();
    uint16_t s = joypad_btn_state;
    uint32_t out = 0;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_UP))     out |= HAL_BTN_UP;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_DOWN))   out |= HAL_BTN_DOWN;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_LEFT))   out |= HAL_BTN_LEFT;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_RIGHT))  out |= HAL_BTN_RIGHT;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_A))      out |= HAL_BTN_A;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_B))      out |= HAL_BTN_B;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_X))      out |= HAL_BTN_X;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_Y))      out |= HAL_BTN_Y;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_L))      out |= HAL_BTN_L;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_R))      out |= HAL_BTN_R;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_START))  out |= HAL_BTN_START;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_SELECT)) out |= HAL_BTN_SELECT;
    return out;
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
    return 3850;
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

static const char *resolve_path(const char *path) {
#ifdef TARGET_NOCTURNAL_RTOS
    if (!path || strcmp(path, "/") == 0) return SDCARD_DIRECTORY;
    return path;
#else
    return (path && *path) ? path : ".";
#endif
}

int hal_fs_list(const char *path, hal_dir_entry_t *out, int max_items) {
#ifdef TARGET_NOCTURNAL_RTOS
    const char *base = resolve_path(path);
    DIR *d = opendir(base);
    if (!d) return -1;
    struct dirent *ent;
    int count = 0;
    while (count < max_items && (ent = readdir(d)) != NULL) {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;
        strncpy(out[count].name, ent->d_name, sizeof(out[count].name) - 1);
        out[count].name[sizeof(out[count].name) - 1] = '\0';
        char full[256];
        snprintf(full, sizeof(full), "%s/%s", base, ent->d_name);
        struct stat st;
        if (stat(full, &st) == 0) {
            out[count].is_dir = S_ISDIR(st.st_mode) ? 1 : 0;
            out[count].size = (uint32_t)st.st_size;
        } else {
            out[count].is_dir = 0;
            out[count].size = 0;
        }
        count++;
    }
    closedir(d);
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
    if (!path || !buf || max_len <= 1) return -1;
    FILE *f = fopen(resolve_path(path), "rb");
    if (!f) return -1;
    size_t n = fread(buf, 1, (size_t)(max_len - 1), f);
    buf[n] = '\0';

cat <<'EOF' > src/platform_nocturnal.c
#include "platform_hal.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdbool.h>

#ifdef TARGET_NOCTURNAL_RTOS
#include <dirent.h>
#include <sys/stat.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <libretro.h>
#include <nocturnal_joypad.h>
#include <helix/nocturnal_paths.h>
#include "../../drivers/sf2000_gfx.h"

#ifdef NOCTURNAL_JOYPAD_POLL
#define CALL_JOYPAD_POLL() NOCTURNAL_JOYPAD_POLL()
#else
#define CALL_JOYPAD_POLL() ((void)0)
#endif

static uint16_t s_canvas_fb[SCREEN_W * SCREEN_H] __attribute__((aligned(32)));
#endif

void hal_init(void) {
#ifdef TARGET_NOCTURNAL_RTOS
    memset(s_canvas_fb, 0, sizeof(s_canvas_fb));
#endif
}

void hal_fb_flush(int16_t x1, int16_t y1, int16_t x2, int16_t y2, const uint16_t *rgb565) {
#ifdef TARGET_NOCTURNAL_RTOS
    if (!rgb565) return;
    if (x1 < 0) x1 = 0;
    if (y1 < 0) y1 = 0;
    if (x2 >= SCREEN_W) x2 = SCREEN_W - 1;
    if (y2 >= SCREEN_H) y2 = SCREEN_H - 1;
    int16_t w = (int16_t)(x2 - x1 + 1);
    for (int16_t y = y1; y <= y2; y++) {
        memcpy(&s_canvas_fb[y * SCREEN_W + x1], rgb565, (size_t)w * sizeof(uint16_t));
        rgb565 += w;
    }
#else
    (void)x1; (void)y1; (void)x2; (void)y2; (void)rgb565;
#endif
}

void hal_fb_present(void) {
#ifdef TARGET_NOCTURNAL_RTOS
    blit_to_screen(s_canvas_fb, SCREEN_W, SCREEN_H, SCREEN_W * sizeof(uint16_t), false, SCALE_STRETCH, false);
#endif
}

uint32_t hal_read_buttons(void) {
#ifdef TARGET_NOCTURNAL_RTOS
    CALL_JOYPAD_POLL();
    uint16_t s = joypad_btn_state;
    uint32_t out = 0;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_UP))     out |= HAL_BTN_UP;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_DOWN))   out |= HAL_BTN_DOWN;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_LEFT))   out |= HAL_BTN_LEFT;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_RIGHT))  out |= HAL_BTN_RIGHT;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_A))      out |= HAL_BTN_A;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_B))      out |= HAL_BTN_B;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_X))      out |= HAL_BTN_X;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_Y))      out |= HAL_BTN_Y;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_L))      out |= HAL_BTN_L;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_R))      out |= HAL_BTN_R;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_START))  out |= HAL_BTN_START;
    if (s & (1U << RETRO_DEVICE_ID_JOYPAD_SELECT)) out |= HAL_BTN_SELECT;
    return out;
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
    return 3850;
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

static const char *resolve_path(const char *path) {
#ifdef TARGET_NOCTURNAL_RTOS
    if (!path || strcmp(path, "/") == 0) return SDCARD_DIRECTORY;
    return path;
#else
    return (path && *path) ? path : ".";
#endif
}

int hal_fs_list(const char *path, hal_dir_entry_t *out, int max_items) {
#ifdef TARGET_NOCTURNAL_RTOS
    const char *base = resolve_path(path);
    DIR *d = opendir(base);
    if (!d) return -1;
    struct dirent *ent;
    int count = 0;
    while (count < max_items && (ent = readdir(d)) != NULL) {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;
        strncpy(out[count].name, ent->d_name, sizeof(out[count].name) - 1);
        out[count].name[sizeof(out[count].name) - 1] = '\0';
        char full[256];
        snprintf(full, sizeof(full), "%s/%s", base, ent->d_name);
        struct stat st;
        if (stat(full, &st) == 0) {
            out[count].is_dir = S_ISDIR(st.st_mode) ? 1 : 0;
            out[count].size = (uint32_t)st.st_size;
        } else {
            out[count].is_dir = 0;
            out[count].size = 0;
        }
        count++;
    }
    closedir(d);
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
    if (!path || !buf || max_len <= 1) return -1;
    FILE *f = fopen(resolve_path(path), "rb");
    if (!f) return -1;
    size_t n = fread(buf, 1, (size_t)(max_len - 1), f);
    buf[n] = '\0';
    fclose(f);
    return (int)n;
}

int hal_fs_write_text(const char *path, const char *buf, int len) {
    if (!path || !buf || len < 0) return -1;
    FILE *f = fopen(resolve_path(path), "wb");
    if (!f) return -1;
    size_t n = fwrite(buf, 1, (size_t)len, f);
    fclose(f);
    return (n == (size_t)len) ? 0 : -1;
}
