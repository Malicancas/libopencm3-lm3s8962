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
# Usando OpenOCD (requer ficheiro de configuração ek-lm3s8962.cfg)

# Reset da placa
reset-lm3s:
	@echo "Resetando LM3S8962..."
	openocd -f board/ek-lm3s8962.cfg \
		-c "init; reset; shutdown" 2>/dev/null || true

# Flash: LED Blink
flash-lm3s: $(OD)/lm3s/lm3s_blink.elf
	@echo "Gravando LM3S8962 Blink..."
	openocd -f board/ek-lm3s8962.cfg \
		-c "init" \
		-c "reset halt" \
		-c "flash write_image erase $(OD)/lm3s/lm3s_blink.elf" \
		-c "verify_image $(OD)/lm3s/lm3s_blink.elf" \
		-c "reset run" \
		-c "shutdown"

# Flash: Botões + LED + Buzzer
flash-lm3s-button: $(OD)/lm3s/lm3s_button.elf
	@echo "Gravando LM3S8962 Button..."
	openocd -f board/ek-lm3s8962.cfg \
		-c "init" \
		-c "reset halt" \
		-c "flash write_image erase $(OD)/lm3s/lm3s_button.elf" \
		-c "verify_image $(OD)/lm3s/lm3s_button.elf" \
		-c "reset run" \
		-c "shutdown"

# Flash: CAN Bus Loopback
flash-lm3s-can: $(OD)/lm3s/lm3s_can.elf
	@echo "Gravando LM3S8962 CAN..."
	openocd -f board/ek-lm3s8962.cfg \
		-c "init" \
		-c "reset halt" \
		-c "flash write_image erase $(OD)/lm3s/lm3s_can.elf" \
		-c "verify_image $(OD)/lm3s/lm3s_can.elf" \
		-c "reset run" \
		-c "shutdown"

# Alternativa usando lm4flash (se estiver instalado)
flash-lm3s-lm4: $(OD)/lm3s/lm3s_blink.bin
	@echo "Gravando LM3S8962 Blink usando lm4flash..."
	lm4flash $(OD)/lm3s/lm3s_blink.bin

flash-lm3s-button-lm4: $(OD)/lm3s/lm3s_button.bin
	@echo "Gravando LM3S8962 Button usando lm4flash..."
	lm4flash $(OD)/lm3s/lm3s_button.bin

.PHONY: realall.really outdir clean all reset-lm3s flash-lm3s flash-lm3s-button flash-lm3s-can flash-lm3s-lm4 flash-lm3s-button-lm4
$(V).SILENT:
