# Toolchain: any arm-none-eabi GCC works. Override CROSS if yours lives
# somewhere specific, e.g. make CROSS=$HOME/workspace/tools/arm-gcc/bin/arm-none-eabi-
CROSS ?= arm-none-eabi-
GCC = $(CROSS)gcc
OBJCOPY = $(CROSS)objcopy
CFLAGS = -mthumb -mthumb-interwork -mcpu=arm7tdmi -O2 -Wall -Wno-unused-variable -Wno-unused-function

all: build/pocket-posse.gba

build:
	mkdir -p build

build/crt0.o: src/crt0.s | build
	$(GCC) $(CFLAGS) -c $< -o $@

build/main.o: src/main.c src/gba.h art/critters.h art/gfx.h art/map.h art/stage.h | build
	$(GCC) $(CFLAGS) -c $< -o $@

build/pocket-posse.elf: build/crt0.o build/main.o src/gba.ld
	$(GCC) -nostartfiles -T src/gba.ld build/crt0.o build/main.o -o $@

build/pocket-posse.gba: build/pocket-posse.elf
	$(OBJCOPY) -O binary $< $@
	python3 tools/fixheader.py $@ "POCKET POSSE" PPSE

clean:
	rm -f build/*.o build/*.elf build/*.gba
