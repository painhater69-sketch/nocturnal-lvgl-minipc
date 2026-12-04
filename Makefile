CC ?= mips-mti-elf-gcc
CFLAGS = -std=c99 -O2 -EL -march=mips32 -msoft-float -Wall -Wextra \
         -DTARGET_NOCTURNAL_RTOS -DLV_CONF_INCLUDE_SIMPLE \
         -Isrc -Ilvgl -I$(NOCTURNAL_SDK)/include

APP_SRCS = src/main.c src/desktop_os.c src/platform_nocturnal.c
LVGL_SRCS := $(shell find lvgl/src -name '*.c' 2>/dev/null)

all: nocturnal_lvgl.elf

lvgl-clone:
	git clone --depth 1 --branch v8.3.11 https://github.com/lvgl/lvgl.git lvgl

nocturnal_lvgl.elf: $(APP_SRCS) $(LVGL_SRCS)
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f nocturnal_lvgl.elf
