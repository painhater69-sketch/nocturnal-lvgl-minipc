#include "lvgl.h"
#include "platform_hal.h"
#include "desktop_os.h"

static lv_disp_draw_buf_t s_draw_buf;
static lv_color_t s_buf1[SCREEN_W * 40];
static lv_color_t s_buf2[SCREEN_W * 40];

static int s_pointer_mode = 0;
static int16_t s_cur_x = SCREEN_W / 2;
static int16_t s_cur_y = SCREEN_H / 2;
static lv_obj_t *s_cursor_obj = NULL;
static uint32_t s_prev_btns = 0;

static void disp_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p) {
    hal_fb_flush(area->x1, area->y1, area->x2, area->y2, (const uint16_t *)color_p);
    if (lv_disp_flush_is_last(drv)) {
        hal_fb_present();
    }
    lv_disp_flush_ready(drv);
}

static void keypad_read_cb(lv_indev_drv_t *drv, lv_indev_data_t *data) {
    (void)drv;
    uint32_t b = hal_read_buttons();
    if (s_pointer_mode) {
        data->state = LV_INDEV_STATE_RELEASED;
        return;
    }
    data->state = LV_INDEV_STATE_PRESSED;
    if (b & HAL_BTN_UP)        data->key = LV_KEY_PREV;
    else if (b & HAL_BTN_DOWN) data->key = LV_KEY_NEXT;
    else if (b & HAL_BTN_LEFT) data->key = LV_KEY_LEFT;
    else if (b & HAL_BTN_RIGHT)data->key = LV_KEY_RIGHT;
    else if (b & HAL_BTN_A)    data->key = LV_KEY_ENTER;
    else if (b & HAL_BTN_B)    data->key = LV_KEY_ESC;
    else data->state = LV_INDEV_STATE_RELEASED;
}

static void pointer_read_cb(lv_indev_drv_t *drv, lv_indev_data_t *data) {
    (void)drv;
    uint32_t b = hal_read_buttons();
    if (!s_pointer_mode) {
        data->state = LV_INDEV_STATE_RELEASED;
        data->point.x = s_cur_x;
        data->point.y = s_cur_y;
        return;
    }
    const int16_t step = 4;
    if (b & HAL_BTN_LEFT)  s_cur_x = (s_cur_x > step) ? (s_cur_x - step) : 0;
    if (b & HAL_BTN_RIGHT) s_cur_x = (s_cur_x + step < SCREEN_W) ? (s_cur_x + step) : (SCREEN_W - 1);
    if (b & HAL_BTN_UP)    s_cur_y = (s_cur_y > step) ? (s_cur_y - step) : 0;
    if (b & HAL_BTN_DOWN)  s_cur_y = (s_cur_y + step < SCREEN_H) ? (s_cur_y + step) : (SCREEN_H - 1);

    data->point.x = s_cur_x;
    data->point.y = s_cur_y;
    data->state = (b & HAL_BTN_A) ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

void minipc_os_main(void) {
    hal_init();
#ifdef TARGET_NOCTURNAL_RTOS
    hal_fs_write_text("/minipc_boot.txt", "step1: lv_init\n", 15);
#endif
#ifdef TARGET_NOCTURNAL_RTOS
    hal_fs_write_text("/minipc_boot.txt", "step1: lv_init\n", 15);
#endif
    lv_init();

    lv_disp_draw_buf_init(&s_draw_buf, s_buf1, s_buf2, SCREEN_W * 40);

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = SCREEN_W;
    disp_drv.ver_res = SCREEN_H;
    disp_drv.flush_cb = disp_flush_cb;
    disp_drv.draw_buf = &s_draw_buf;
    lv_disp_drv_register(&disp_drv);

    lv_group_t *grp = lv_group_create();
    lv_group_set_default(grp);

    static lv_indev_drv_t kp_drv;
    lv_indev_drv_init(&kp_drv);
    kp_drv.type = LV_INDEV_TYPE_KEYPAD;
    kp_drv.read_cb = keypad_read_cb;
    lv_indev_t *kp_indev = lv_indev_drv_register(&kp_drv);
    lv_indev_set_group(kp_indev, grp);

    static lv_indev_drv_t ptr_drv;
    lv_indev_drv_init(&ptr_drv);
    ptr_drv.type = LV_INDEV_TYPE_POINTER;
    ptr_drv.read_cb = pointer_read_cb;
    lv_indev_t *ptr_indev = lv_indev_drv_register(&ptr_drv);

    s_cursor_obj = lv_label_create(lv_scr_act());
    lv_label_set_text(s_cursor_obj, LV_SYMBOL_GPS);
    lv_obj_add_flag(s_cursor_obj, LV_OBJ_FLAG_HIDDEN);
    lv_indev_set_cursor(ptr_indev, s_cursor_obj);

    desktop_os_init(grp);
#ifdef TARGET_NOCTURNAL_RTOS
    hal_fs_write_text("/minipc_boot.txt", "step2: desktop_ready\n", 21);
#endif
#ifdef TARGET_NOCTURNAL_RTOS
    hal_fs_write_text("/minipc_boot.txt", "step2: desktop_ready\n", 21);
#endif

    uint32_t last_tick = hal_tick_ms();
    uint32_t last_status = last_tick;
    int loop_limit = 0;

    for (;;) {
        uint32_t now = hal_tick_ms();
        lv_tick_inc(now - last_tick);
        last_tick = now;

        uint32_t btns = hal_read_buttons();
        uint32_t pressed = btns & ~s_prev_btns;
        s_prev_btns = btns;

        if ((btns & (HAL_BTN_L | HAL_BTN_R | HAL_BTN_SELECT)) == (HAL_BTN_L | HAL_BTN_R | HAL_BTN_SELECT)) {
            break;
        }
        if (pressed & HAL_BTN_SELECT) {
            s_pointer_mode = !s_pointer_mode;
            if (s_pointer_mode) lv_obj_clear_flag(s_cursor_obj, LV_OBJ_FLAG_HIDDEN);
            else lv_obj_add_flag(s_cursor_obj, LV_OBJ_FLAG_HIDDEN);
        }
        if (pressed & HAL_BTN_START) {
            desktop_os_toggle_start_menu();
        }
        if (now - last_status >= 1000U) {
            last_status = now;
            desktop_os_update_status(s_pointer_mode, hal_battery_percent(), now / 1000U);
        }

        lv_timer_handler();
        hal_sleep_ms(16);

#ifndef TARGET_NOCTURNAL_RTOS
        if (++loop_limit >= 3) break;
#else
        (void)loop_limit;
#endif
    }
}

#ifndef TARGET_NOCTURNAL_RTOS
int main(void) {
    minipc_os_main();
    return 0;
}
#endif
