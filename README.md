# LM3S8962 Evaluation Board - libopencm3

Exemplos para **Texas Instruments LM3S8962 Evaluation Board** usando libopencm3.

## Hardware

- **MCU**: LM3S8962 (Stellaris Cortex-M3 @ 50MHz)
- **Flash**: 256KB @ 0x00000000
- **RAM**: 64KB @ 0x20000000
- **LED**: GPIO PF0 (User LED)
- **Botão**: GPIO PF1 (SELECT button)

## Como compilar

### 1. Compilar biblioteca libopencm3

```bash
make -C libopencm3 TARGETS=lm3s
```

### 2. Compilar os exemplos

```bash
make
```

Isso irá gerar:
- `bin/lm3s/lm3s_blink.bin` - LED piscando
- `bin/lm3s/lm3s_button.bin` - Botão controla LED
- `bin/lm3s/lm3s_test_all_leds.bin` - Testa todos os LEDs possíveis

## Como gravar (flash)

### Usando OpenOCD (Recomendado)

```bash
# LED Blink
make flash-lm3s

# Botão
make flash-lm3s-button

# Teste todos os LEDs
make flash-lm3s-test
```

### Usando lm4flash (alternativa)

```bash
# LED Blink
make flash-lm3s-lm4

# Botão
make flash-lm3s-button-lm4
```

## Exemplos disponíveis

### lm3s_blink.c
LED pisca usando delay por software. Demonstra:
- Configuração básica de GPIO
- Habilitação de clock periférico via `SYSCTL_RCGC2`
- Controle direto de LED

### lm3s_button.c
Botão SELECT controla o LED. Demonstra:
- GPIO como entrada com pull-up
- Leitura de botão
- Controle de LED

### lm3s_test_all_leds.c
Pisca sequencialmente vários pinos para identificar qual LED está na placa.

## Pinout LM3S8962 Eval Board

```
LED (User)    : PF0
Button SELECT : PF1
Button UP     : PE0
Button DOWN   : PE1
Button LEFT   : PE2
Button RIGHT  : PE3
UART0 TX      : PA1
UART0 RX      : PA0
```

## Troubleshooting

### LED não pisca após gravação
1. Verifique se a placa está conectada corretamente
2. Tente resetar a placa fisicamente
3. Execute `make flash-lm3s-test` para identificar qual LED funciona
4. Use `make reset-lm3s` antes de gravar

### Erro "Timeout during WAIT recovery"
- Desconecte e reconecte a placa
- Pressione o botão RESET durante a gravação
- Tente: `make reset-lm3s` e depois `make flash-lm3s`

## Referências

- [libopencm3 Documentation](https://libopencm3.org/)
- [LM3S8962 Datasheet](https://www.ti.com/product/LM3S8962)
- [LM3S8962 Evaluation Kit User Guide](https://www.ti.com/tool/EKK-LM3S8962)