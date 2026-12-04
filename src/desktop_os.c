/**
 * desktop_os.c — Оконный рабочий стол Mini-PC на LVGL (320x240)
 * - 4 иконки рабочего стола (Files, Terminal, Notepad, SysInfo)
 * - Панель задач 24px (Пуск, режим [KEY]/[PTR], батарея, часы)
 * - Плавающие окна lv_win с кнопкой закрытия [X]
 */
#include "desktop_os.h"
#include "platform_hal.h"
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

static lv_obj_t *s_desktop = NULL;
static lv_obj_t *s_taskbar = NULL;
static lv_obj_t *s_start_menu = NULL;
static lv_obj_t *s_status_lbl = NULL;
static lv_obj_t *s_active_win = NULL;
static lv_group_t *s_group = NULL;

static void close_active_win(lv_event_t *e) {
    (void)e;
    if (s_active_win) {
        lv_obj_del(s_active_win);
        s_active_win = NULL;
    }
}

static lv_obj_t *create_app_window(const char *title) {
    if (s_active_win) {
        lv_obj_del(s_active_win);
        s_active_win = NULL;
    }
    if (s_start_menu) lv_obj_add_flag(s_start_menu, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *win = lv_win_create(s_desktop, 22);
    lv_obj_set_size(win, 304, 200);
    lv_obj_align(win, LV_ALIGN_TOP_MID, 0, 8);
    lv_win_add_title(win, title);

    lv_obj_t *close_btn = lv_win_add_btn(win, LV_SYMBOL_CLOSE, 22);
    lv_obj_add_event_cb(close_btn, close_active_win, LV_EVENT_CLICKED, NULL);
    if (s_group) lv_group_add_obj(s_group, close_btn);

    s_active_win = win;
    return lv_win_get_content(win);
}

/* --- 1. Файловый менеджер (Проводник) --- */
static void open_files_app(lv_event_t *e) {
    (void)e;
    lv_obj_t *cont = create_app_window("Files (/media/mmcblk0)");
    lv_obj_t *list = lv_list_create(cont);
    lv_obj_set_size(list, lv_pct(100), lv_pct(100));

    hal_dir_entry_t entries[16];
    int n = hal_fs_list("/", entries, 16);
    if (n <= 0) {
        lv_list_add_text(list, "Empty or SD not mounted");
        return;
    }
    for (int i = 0; i < n; i++) {
        char line[96];
        snprintf(line, sizeof(line), "%s (%lu B)", entries[i].name, (unsigned long)entries[i].size);
        lv_obj_t *btn = lv_list_add_btn(list, entries[i].is_dir ? LV_SYMBOL_DIRECTORY : LV_SYMBOL_FILE, line);
        if (s_group) lv_group_add_obj(s_group, btn);
    }
}

/* --- 2. Блокнот + Экранная клавиатура --- */
static lv_obj_t *s_note_ta = NULL;
static void save_note_cb(lv_event_t *e) {
    (void)e;
    if (!s_note_ta) return;
    const char *txt = lv_textarea_get_text(s_note_ta);
    hal_fs_write_text("/notes.txt", txt, (int)strlen(txt));
}

static void open_notepad_app(lv_event_t *e) {
    (void)e;
    lv_obj_t *cont = create_app_window("Notepad");
    s_note_ta = lv_textarea_create(cont);
    lv_obj_set_size(s_note_ta, 280, 68);
    lv_obj_align(s_note_ta, LV_ALIGN_TOP_MID, 0, 2);

    char buf[256];
    if (hal_fs_read_text("/notes.txt", buf, sizeof(buf)) > 0) {
        lv_textarea_set_text(s_note_ta, buf);
    }

    lv_obj_t *save_btn = lv_btn_create(cont);
    lv_obj_set_size(save_btn, 64, 20);
    lv_obj_align(save_btn, LV_ALIGN_TOP_RIGHT, -4, 74);
    lv_obj_t *lbl = lv_label_create(save_btn);
    lv_label_set_text(lbl, "Save");
    lv_obj_center(lbl);
    lv_obj_add_event_cb(save_btn, save_note_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *kb = lv_keyboard_create(cont);
    lv_obj_set_size(kb, 286, 78);
    lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_keyboard_set_textarea(kb, s_note_ta);

    if (s_group) {
        lv_group_add_obj(s_group, s_note_ta);
        lv_group_add_obj(s_group, save_btn);
        lv_group_add_obj(s_group, kb);
    }
}

/* --- 3. Терминал (Shell) --- */
static lv_obj_t *s_term_out = NULL;
static void term_cmd_cb(lv_event_t *e) {
    lv_obj_t *ta = lv_event_get_target(e);
    const char *cmd = lv_textarea_get_text(ta);
    if (!s_term_out || !cmd || !cmd[0]) return;

    char reply[192];
    if (strcmp(cmd, "uname") == 0) {
        snprintf(reply, sizeof(reply), "\nNocturnalRTOS MIPS32r1 B210");
    } else if (strcmp(cmd, "free") == 0) {
        snprintf(reply, sizeof(reply), "\nRAM: 128MB total | LVGL heap: 512KB");
    } else if (strcmp(cmd, "bat") == 0) {
        snprintf(reply, sizeof(reply), "\nBattery: %d mV (%d%%)", hal_battery_mv(), hal_battery_percent());
    } else {
        snprintf(reply, sizeof(reply), "\ncmd: %s (try: uname, free, bat)", cmd);
    }
    lv_label_ins_text(s_term_out, LV_LABEL_POS_LAST, reply);
    lv_textarea_set_text(ta, "");
}

static void open_terminal_app(lv_event_t *e) {
    (void)e;
    lv_obj_t *cont = create_app_window("Terminal");
    lv_obj_set_style_bg_color(cont, lv_color_hex(0x0D1117), 0);

    s_term_out = lv_label_create(cont);
    lv_obj_set_style_text_color(s_term_out, lv_color_hex(0x3FB950), 0);
    lv_label_set_text(s_term_out, "NocturnalShell v1.0\n$ uname / free / bat");
    lv_obj_set_size(s_term_out, 276, 120);
    lv_obj_align(s_term_out, LV_ALIGN_TOP_LEFT, 4, 2);

    lv_obj_t *in = lv_textarea_create(cont);
    lv_textarea_set_one_line(in, true);
    lv_textarea_set_placeholder_text(in, "$ command...");
    lv_obj_set_size(in, 276, 28);
    lv_obj_align(in, LV_ALIGN_BOTTOM_MID, 0, -2);
    lv_obj_add_event_cb(in, term_cmd_cb, LV_EVENT_READY, NULL);
    if (s_group) lv_group_add_obj(s_group, in);
}

/* --- 4. Информация о системе --- */
static void open_sysinfo_app(lv_event_t *e) {
    (void)e;
    lv_obj_t *cont = create_app_window("System Info");
    lv_obj_t *lbl = lv_label_create(cont);
    char info[256];
    snprintf(info, sizeof(info),
        "OS: NocturnalOS LVGL Mini-PC\n"
        "CPU: HCSEMI B210 (MIPS32r1)\n"
        "Display: 320x240 RGB565\n"
        "RAM: 128 MB\n"
        "Battery: %d mV (%d%%)\n"
        "Input: Select = Key/Mouse",
        hal_battery_mv(), hal_battery_percent());
    lv_label_set_text(lbl, info);
    lv_obj_align(lbl, LV_ALIGN_TOP_LEFT, 6, 6);
}

static void start_btn_cb(lv_event_t *e) {
    (void)e;
    desktop_os_toggle_start_menu();
}

static lv_obj_t *add_desktop_icon(const char *sym, const char *title, int x, int y, lv_event_cb_t cb) {
    lv_obj_t *btn = lv_btn_create(s_desktop);
    lv_obj_set_size(btn, 64, 54);
    lv_obj_set_pos(btn, x, y);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x164E63), 0);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *lbl = lv_label_create(btn);
    char txt[48];
    snprintf(txt, sizeof(txt), "%s\n%s", sym, title);
    lv_label_set_text(lbl, txt);
    lv_obj_center(lbl);

    if (s_group) lv_group_add_obj(s_group, btn);
    return btn;
}

void desktop_os_init(lv_group_t *keypad_group) {
    s_group = keypad_group;
    s_desktop = lv_scr_act();
    lv_obj_set_style_bg_color(s_desktop, lv_color_hex(0x008080), 0); /* Классический Win95 Teal */

    /* Иконки на рабочем столе */
    add_desktop_icon(LV_SYMBOL_DIRECTORY, "Files",    14, 14,  open_files_app);
    add_desktop_icon(LV_SYMBOL_EDIT,      "Notepad",  14, 78,  open_notepad_app);
    add_desktop_icon(LV_SYMBOL_KEYBOARD,  "Terminal", 14, 142, open_terminal_app);
    add_desktop_icon(LV_SYMBOL_SETTINGS,  "SysInfo",  92, 14,  open_sysinfo_app);

    /* Панель задач (внизу, 24 px) */
    s_taskbar = lv_obj_create(s_desktop);
    lv_obj_set_size(s_taskbar, SCREEN_W, 24);
    lv_obj_align(s_taskbar, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_pad_all(s_taskbar, 2, 0);
    lv_obj_set_style_radius(s_taskbar, 0, 0);
    lv_obj_set_style_bg_color(s_taskbar, lv_color_hex(0xC0C0C0), 0);

    lv_obj_t *start_btn = lv_btn_create(s_taskbar);
    lv_obj_set_size(start_btn, 58, 18);
    lv_obj_align(start_btn, LV_ALIGN_LEFT_MID, 2, 0);
    lv_obj_add_event_cb(start_btn, start_btn_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *start_lbl = lv_label_create(start_btn);
    lv_label_set_text(start_lbl, LV_SYMBOL_HOME " Start");
    lv_obj_center(start_lbl);
    if (s_group) lv_group_add_obj(s_group, start_btn);

    s_status_lbl = lv_label_create(s_taskbar);
    lv_obj_set_style_text_color(s_status_lbl, lv_color_hex(0x111111), 0);
    lv_obj_align(s_status_lbl, LV_ALIGN_RIGHT_MID, -4, 0);
    desktop_os_update_status(0, hal_battery_percent(), 0);

    /* Всплывающее меню «Пуск» */
    s_start_menu = lv_list_create(s_desktop);
    lv_obj_set_size(s_start_menu, 140, 124);
    lv_obj_align(s_start_menu, LV_ALIGN_BOTTOM_LEFT, 2, -26);
    lv_obj_add_flag(s_start_menu, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *b1 = lv_list_add_btn(s_start_menu, LV_SYMBOL_DIRECTORY, "Files");
    lv_obj_t *b2 = lv_list_add_btn(s_start_menu, LV_SYMBOL_EDIT,      "Notepad");
    lv_obj_t *b3 = lv_list_add_btn(s_start_menu, LV_SYMBOL_KEYBOARD,  "Terminal");
    lv_obj_t *b4 = lv_list_add_btn(s_start_menu, LV_SYMBOL_SETTINGS,  "SysInfo");
    lv_obj_add_event_cb(b1, open_files_app,    LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(b2, open_notepad_app,  LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(b3, open_terminal_app, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(b4, open_sysinfo_app,  LV_EVENT_CLICKED, NULL);
    if (s_group) {
        lv_group_add_obj(s_group, b1);
        lv_group_add_obj(s_group, b2);
        lv_group_add_obj(s_group, b3);
        lv_group_add_obj(s_group, b4);
    }
}

void desktop_os_update_status(int pointer_mode, int bat_pct, uint32_t uptime_sec) {
    if (!s_status_lbl) return;
    char buf[48];
    uint32_t mins = (uptime_sec / 60U) % 60U;
    uint32_t secs = uptime_sec % 60U;
    snprintf(buf, sizeof(buf), "[%s] %d%% %02lu:%02lu",
        pointer_mode ? "PTR" : "KEY", bat_pct,
        (unsigned long)mins, (unsigned long)secs);
    lv_label_set_text(s_status_lbl, buf);
}

void desktop_os_toggle_start_menu(void) {
    if (!s_start_menu) return;
    if (lv_obj_has_flag(s_start_menu, LV_OBJ_FLAG_HIDDEN)) {
        lv_obj_clear_flag(s_start_menu, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(s_start_menu);
    } else {
        lv_obj_add_flag(s_start_menu, LV_OBJ_FLAG_HIDDEN);
    }
}
