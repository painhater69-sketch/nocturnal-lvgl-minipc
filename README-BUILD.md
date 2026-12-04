# NocturnalOS LVGL Mini-PC (SF2000 / GB300 v1.4)

Готовый C99 + LVGL v8.3 каркас оконного мини-ПК (320×240 RGB565).

## Что уже реализовано
- **Рабочий стол (`src/desktop_os.c`)**: 4 иконки, панель задач 24px, кнопка и меню «Пуск», плавающие окна `lv_win`.
- **4 встроенные программы**: Файловый менеджер (`Files`), Блокнот с экранной клавиатурой (`Notepad`), Терминал (`Terminal`), Информация о системе (`SysInfo`).
- **Два режима ввода (`src/main.c`)**: переключение по `SELECT` между `KEYPAD` (навигация кнопками) и `POINTER` (виртуальный курсор мыши).
- **Утилита CRC32 (`tools/crc32_patch.py`)** для подписи `bisrv.asd`.

## Важно для GB300 v1.4 (`lcd_id=0x009306`)
Официальный `NocturnalRTOS` ориентирован на SF2000 (`st7789v2`). При интеграции в `NocturnalRTOS-Manifest` подключите `hal_fb_flush()` и `hal_read_buttons()` в `src/platform_nocturnal.c` к вашим функциям инициализации LCD `0x009306` и GPIO-кнопок GB300.

## Сборка под Linux / WSL2
1. Установите тулчейн (`mips-mti-elf-gcc` или `mipsel-none-elf-gcc` из `NocturnalRTOS-Manifest`).
2. Скачайте LVGL v8.3.11: `make lvgl-clone`
3. Укажите путь к SDK: `export NOCTURNAL_SDK=/path/to/NocturnalRTOS`
4. Соберите проект: `make`
