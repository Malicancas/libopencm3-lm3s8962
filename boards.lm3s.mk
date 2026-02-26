# LM3S8962 Evaluation Board Configuration
# LED: PF0 (User LED na board)
# Cortex-M3 @ 50MHz (max)

# Flags de compilação para LM3S8962
LM3S_COMPILE_FLAGS=$(M3_FLAGS) -DLM3S8962 -T ld.lm3s.basic
LM3S_LINK_FLAGS=-L./libopencm3/lib -lopencm3_lm3s

# Todos os binários para LM3S
BOARDS_LM3S_ELF=$(OD)/lm3s/lm3s_blink.elf $(OD)/lm3s/lm3s_button.elf $(OD)/lm3s/lm3s_test_all_leds.elf $(OD)/lm3s/lm3s_oled.elf
BOARDS_LM3S_BIN=$(OD)/lm3s/lm3s_blink.bin $(OD)/lm3s/lm3s_button.bin $(OD)/lm3s/lm3s_test_all_leds.bin $(OD)/lm3s/lm3s_oled.bin
BOARDS_LM3S_HEX=$(OD)/lm3s/lm3s_blink.hex $(OD)/lm3s/lm3s_button.hex $(OD)/lm3s/lm3s_test_all_leds.hex $(OD)/lm3s/lm3s_oled.hex

# Versão básica blink
$(OD)/lm3s/lm3s_blink.elf: lm3s_blink.c libopencm3/lib/libopencm3_lm3s.a
	@echo "  Building LM3S8962 Blink -> $@"
	mkdir -p $(OD)/lm3s
	$(CC) $(LM3S_COMPILE_FLAGS) lm3s_blink.c -o $@ $(LM3S_LINK_FLAGS)

# Versão com botão
$(OD)/lm3s/lm3s_button.elf: lm3s_button.c libopencm3/lib/libopencm3_lm3s.a
	@echo "  Building LM3S8962 Button -> $@"
	mkdir -p $(OD)/lm3s
	$(CC) $(LM3S_COMPILE_FLAGS) lm3s_button.c -o $@ $(LM3S_LINK_FLAGS)

# Versão test all LEDs
$(OD)/lm3s/lm3s_test_all_leds.elf: lm3s_test_all_leds.c libopencm3/lib/libopencm3_lm3s.a
	@echo "  Building LM3S8962 Test All LEDs -> $@"
	mkdir -p $(OD)/lm3s
	$(CC) $(LM3S_COMPILE_FLAGS) lm3s_test_all_leds.c -o $@ $(LM3S_LINK_FLAGS)

# Versão OLED Display
$(OD)/lm3s/lm3s_oled.elf: lm3s_oled.c libopencm3/lib/libopencm3_lm3s.a
	@echo "  Building LM3S8962 OLED Display -> $@"
	mkdir -p $(OD)/lm3s
	$(CC) $(LM3S_COMPILE_FLAGS) lm3s_oled.c -o $@ $(LM3S_LINK_FLAGS)
