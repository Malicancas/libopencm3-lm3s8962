# LM3S8962 Evaluation Board Configuration
# Cortex-M3 @ 50MHz (PLL, cristal 8 MHz)
#
# Hardware:
#   LED    : PF0 (User LED)
#   Botões : PF1 (SELECT), PE0-PE3 (UP/DOWN/LEFT/RIGHT)
#   Buzzer : PG1
#   CAN    : PD0 (CAN0RX), PD1 (CAN0TX) — transceiver on-board, conector J4

# Flags de compilação para LM3S8962
LM3S_COMPILE_FLAGS=$(M3_FLAGS) -DLM3S8962 -T ld.lm3s.basic
LM3S_LINK_FLAGS=-L./libopencm3/lib -lopencm3_lm3s

# Todos os binários para LM3S
BOARDS_LM3S_ELF=$(OD)/lm3s/lm3s_blink.elf $(OD)/lm3s/lm3s_button.elf $(OD)/lm3s/lm3s_can.elf
BOARDS_LM3S_BIN=$(OD)/lm3s/lm3s_blink.bin $(OD)/lm3s/lm3s_button.bin $(OD)/lm3s/lm3s_can.bin
BOARDS_LM3S_HEX=$(OD)/lm3s/lm3s_blink.hex $(OD)/lm3s/lm3s_button.hex $(OD)/lm3s/lm3s_can.hex

# LED Blink
$(OD)/lm3s/lm3s_blink.elf: lm3s_blink.c libopencm3/lib/libopencm3_lm3s.a
	@echo "  Building LM3S8962 Blink -> $@"
	@mkdir -p $(OD)/lm3s
	$(CC) $(LM3S_COMPILE_FLAGS) lm3s_blink.c -o $@ $(LM3S_LINK_FLAGS)

# Botões + LED + Buzzer
$(OD)/lm3s/lm3s_button.elf: lm3s_button.c libopencm3/lib/libopencm3_lm3s.a
	@echo "  Building LM3S8962 Button -> $@"
	@mkdir -p $(OD)/lm3s
	$(CC) $(LM3S_COMPILE_FLAGS) lm3s_button.c -o $@ $(LM3S_LINK_FLAGS)

# CAN Bus Loopback Test
$(OD)/lm3s/lm3s_can.elf: lm3s_can.c libopencm3/lib/libopencm3_lm3s.a
	@echo "  Building LM3S8962 CAN -> $@"
	@mkdir -p $(OD)/lm3s
	$(CC) $(LM3S_COMPILE_FLAGS) lm3s_can.c -o $@ $(LM3S_LINK_FLAGS)
