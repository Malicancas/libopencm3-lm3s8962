PREFIX?=arm-none-eabi-
CC=$(PREFIX)gcc
OBJCOPY=$(PREFIX)objcopy
OD=bin

all: realall.really

SFLAGS= --static -nostartfiles -std=c11 -g3 -Os
SFLAGS+= -fno-common -ffunction-sections -fdata-sections
SFLAGS+= -I./libopencm3/include -L./libopencm3/lib
LFLAGS+=-Wl,--start-group -lc -lgcc -lnosys -Wl,--end-group

# Cortex-M3 for LM3S8962
M3_FLAGS= $(SFLAGS) -mcpu=cortex-m3 -mthumb -msoft-float

include boards.lm3s.mk

realall.really: outdir $(BOARDS_LM3S_ELF) $(BOARDS_LM3S_BIN) $(BOARDS_LM3S_HEX)

libopencm3/Makefile:
	@echo "Initializing libopencm3 submodule"
	git submodule update --init

libopencm3/lib/libopencm3_%.a: libopencm3/Makefile
	$(MAKE) -C libopencm3

%.bin: %.elf
	@#printf "  OBJCOPY $(*).bin\n"
	$(OBJCOPY) -Obinary $(*).elf $(*).bin

%.hex: %.elf
	@#printf "  OBJCOPY $(*).hex\n"
	$(OBJCOPY) -Oihex $(*).elf $(*).hex

outdir:
	mkdir -p $(OD)/lm3s

clean:
	$(RM) $(BOARDS_LM3S_ELF) $(BOARDS_LM3S_BIN) $(BOARDS_LM3S_HEX)

# Flash targets para LM3S8962
# Usando OpenOCD (mais comum/disponível)

# Reset da placa LM3S
reset-lm3s:
	@echo "Resetando LM3S8962..."
	openocd -f board/ek-lm3s8962.cfg \
		-c "init; reset; shutdown" 2>/dev/null || true

flash-lm3s: $(OD)/lm3s/lm3s_blink.elf
	@echo "Gravando LM3S8962 Blink usando OpenOCD..."
	openocd -f board/ek-lm3s8962.cfg \
		-c "init" \
		-c "reset halt" \
		-c "flash write_image erase $(OD)/lm3s/lm3s_blink.elf" \
		-c "verify_image $(OD)/lm3s/lm3s_blink.elf" \
		-c "reset run" \
		-c "shutdown"

flash-lm3s-button: $(OD)/lm3s/lm3s_button.elf
	@echo "Gravando LM3S8962 Button usando OpenOCD..."
	openocd -f board/ek-lm3s8962.cfg \
		-c "init" \
		-c "reset halt" \
		-c "flash write_image erase $(OD)/lm3s/lm3s_button.elf" \
		-c "verify_image $(OD)/lm3s/lm3s_button.elf" \
		-c "reset run" \
		-c "shutdown"

# Testa todos os LEDs possíveis
flash-lm3s-test: $(OD)/lm3s/lm3s_test_all_leds.elf
	@echo "Gravando LM3S8962 Test All LEDs..."
	openocd -f board/ek-lm3s8962.cfg \
		-c "init" \
		-c "reset halt" \
		-c "flash write_image erase $(OD)/lm3s/lm3s_test_all_leds.elf" \
		-c "verify_image $(OD)/lm3s/lm3s_test_all_leds.elf" \
		-c "reset run" \
		-c "shutdown"

# Flash OLED Display
flash-lm3s-oled: $(OD)/lm3s/lm3s_oled.elf
	@echo "Gravando LM3S8962 OLED Display usando OpenOCD..."
	openocd -f board/ek-lm3s8962.cfg \
		-c "init" \
		-c "reset halt" \
		-c "flash write_image erase $(OD)/lm3s/lm3s_oled.elf" \
		-c "verify_image $(OD)/lm3s/lm3s_oled.elf" \
		-c "reset run" \
		-c "shutdown"

# Alternativa usando lm4flash (se estiver instalado)
flash-lm3s-lm4: $(OD)/lm3s/lm3s_blink.bin
	@echo "Gravando LM3S8962 Blink usando lm4flash..."
	lm4flash $(OD)/lm3s/lm3s_blink.bin

flash-lm3s-button-lm4: $(OD)/lm3s/lm3s_button.bin
	@echo "Gravando LM3S8962 Button usando lm4flash..."
	lm4flash $(OD)/lm3s/lm3s_button.bin

flash-lm3s-oled-lm4: $(OD)/lm3s/lm3s_oled.bin
	@echo "Gravando LM3S8962 OLED usando lm4flash..."
	lm4flash $(OD)/lm3s/lm3s_oled.bin

.PHONY: realall.really outdir clean all reset-lm3s flash-lm3s flash-lm3s-button flash-lm3s-test flash-lm3s-oled flash-lm3s-lm4 flash-lm3s-button-lm4 flash-lm3s-oled-lm4
$(V).SILENT:
