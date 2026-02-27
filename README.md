# Programação Bare-Metal do Microcontrolador LM3S8962 com a Biblioteca libopencm3

**Exemplos didácticos de firmware para a placa de avaliação EK-LM3S8962 da Texas Instruments**

<p align="center">
  <img src="blink.gif" alt="EK-LM3S8962 — LED a piscar" width="480">
</p>

---

## Resumo

O presente repositório contém um conjunto de exemplos de programação bare-metal
para o microcontrolador **LM3S8962** (ARM Cortex-M3), desenvolvidos sobre a
placa de avaliação **EK-LM3S8962** da Texas Instruments. Os exemplos utilizam
exclusivamente ferramentas open-source — a biblioteca **libopencm3** como camada
de abstracção de hardware (HAL), o compilador cruzado **GNU ARM Embedded
Toolchain** e o programador/debugger **OpenOCD** — constituindo assim uma
alternativa completamente livre ao ecossistema proprietário StellarisWare/TivaWare.

O objectivo é demonstrar, de forma progressiva, os conceitos fundamentais da
programação de sistemas embebidos: controlo de GPIO, leitura de entradas
digitais, geração de sinais acústicos por software e comunicação via barramento
CAN 2.0, com acesso directo a registos quando a biblioteca não disponibiliza
drivers para o periférico pretendido.

---

## Índice

- [A Biblioteca libopencm3](#a-biblioteca-libopencm3)
- [Hardware Utilizado](#hardware-utilizado)
- [Estrutura do Repositório](#estrutura-do-repositório)
- [Pré-requisitos](#pré-requisitos)
- [Instalação e Compilação](#instalação-e-compilação)
- [Descrição dos Exemplos](#descrição-dos-exemplos)
- [Mapeamento de Pinos (Pinout)](#mapeamento-de-pinos-pinout)
- [Arquitectura do Sistema de Build](#arquitectura-do-sistema-de-build)
- [Notas Técnicas e Limitações](#notas-técnicas-e-limitações)
- [Resolução de Problemas](#resolução-de-problemas)
- [Referências Bibliográficas](#referências-bibliográficas)

---

## A Biblioteca libopencm3

### Enquadramento

O desenvolvimento de firmware para microcontroladores ARM Cortex-M exige,
tipicamente, uma camada de software que abstraia o acesso aos registos de
hardware, fornecendo uma API de nível superior. Os fabricantes de silício
disponibilizam as suas próprias bibliotecas — no caso da Texas Instruments, o
**StellarisWare** (posteriormente renomeado **TivaWare**) — mas estas são
distribuídas sob licenças proprietárias, o que limita a sua redistribuição e
adaptação em contextos académicos e de investigação.

A **libopencm3** (acrónimo de *Library for Open-source Cortex-M3*) surge como
uma alternativa de código aberto. Trata-se de uma biblioteca de firmware
*bare-metal* para microcontroladores ARM Cortex-M, licenciada sob **LGPL v3**
(GNU Lesser General Public License, versão 3). Esta licença permite a
utilização da biblioteca em projectos proprietários sem obrigação de publicar
o código da aplicação, desde que a própria biblioteca não seja modificada sem
redistribuição das alterações — um compromisso equilibrado entre liberdade de
uso e protecção do ecossistema open-source.

### Características Principais

A libopencm3 foi concebida com os seguintes princípios:

1. **Portabilidade** — Suporta múltiplas famílias de microcontroladores de
   diferentes fabricantes (STMicroelectronics STM32, Texas Instruments LM3S/LM4F,
   NXP LPC, Atmel SAM, SiLabs EFM32, Nordic nRF, entre outros).

2. **Leveza** — Ao contrário de frameworks mais pesados (como o STM32 HAL da
   ST), a libopencm3 gera código compacto, adequado a sistemas com recursos
   limitados. Os binários dos exemplos deste repositório ocupam entre 908 e
   1604 bytes de Flash.

3. **Acesso directo ao hardware** — A biblioteca não oculta os registos do
   periférico; pelo contrário, expõe macros (e.g. `GPIO_DIR()`, `GPIO_DEN()`,
   `SYSTEMCONTROL_RCGC2`) que mapeiam directamente a posições de memória
   definidas no datasheet do fabricante.

4. **Startup code e vector table** — A biblioteca fornece o código de
   inicialização do processador (cópia da secção `.data` da Flash para a RAM,
   inicialização da secção `.bss` a zero) e a tabela de vectores de
   interrupção, dispensando o programador de implementar estes mecanismos.

### Suporte para a Família LM3S

O suporte da libopencm3 para a família LM3S da Texas Instruments é
**parcial**, cobrindo apenas os periféricos fundamentais:

| Módulo | Funções Disponíveis | Estado |
| ------ | ------------------- | ------ |
| GPIO | `gpio_set()`, `gpio_clear()`, macros `GPIO_DIR()`, `GPIO_DEN()`, `GPIO_PUR()`, `GPIO_AFSEL()` | ✓ Funcional |
| System Control | `SYSTEMCONTROL_RCGC0/1/2` (activação de clocks) | ✓ Funcional |
| UART | Definições de registos | ✓ Parcial |
| Vector Table | Reset handler, startup code | ✓ Funcional |
| RCC / PLL | `rcc_clock_setup_in_xtal_8mhz_out_50mhz()` | ✗ Instável* |
| SSI/SPI | — | ✗ Ausente |
| CAN | — | ✗ Ausente |
| ADC | — | ✗ Ausente |
| Timer / PWM | — | ✗ Ausente |
| I²C | — | ✗ Ausente |

> **\*Nota importante:** A função `rcc_clock_setup_in_xtal_8mhz_out_50mhz()`
> da libopencm3, destinada a configurar o PLL para 50 MHz a partir do cristal
> externo de 8 MHz, revelou-se **instável na EK-LM3S8962**, provocando o
> bloqueio do processador durante a inicialização. Por esta razão, os exemplos
> de GPIO (blink e button) utilizam o **oscilador interno** do microcontrolador
> (~12 MHz), sem configuração de PLL. O exemplo CAN mantém a chamada ao PLL
> por necessidade de bit timing preciso, mas pode requerer ajustes.

Para os periféricos não cobertos pela biblioteca (nomeadamente o controlador
CAN), recorre-se ao **acesso directo aos registos**, utilizando a macro
`MMIO32()` da libopencm3 para mapear endereços de memória definidos no
datasheet do LM3S8962.

### Integração no Projecto

A libopencm3 é incluída neste repositório como **git submodule**, o que
permite manter uma referência fixa a uma versão específica da biblioteca sem
duplicar o seu código-fonte. A compilação produz uma biblioteca estática
(`libopencm3_lm3s.a`) que é linkada aos executáveis na fase de ligação
(*linking*).

---

## Hardware Utilizado

### Placa de Avaliação EK-LM3S8962

| Característica | Especificação |
| -------------- | ------------- |
| Microcontrolador | LM3S8962 (ARM Cortex-M3, Texas Instruments) |
| Memória Flash | 256 KB (endereço base `0x00000000`) |
| Memória RAM | 64 KB (endereço base `0x20000000`) |
| Frequência máxima | 50 MHz (PLL + cristal externo de 8 MHz) |
| Frequência utilizada | ~12 MHz (oscilador interno, sem PLL) |
| Portas GPIO | 42 pinos distribuídos por 7 ports (A–G) |
| UART | 3 módulos |
| CAN | 1 módulo CAN 2.0 A/B, transceiver SN65HVD232 on-board |
| Display OLED | 128×96 pixels, controlador SSD1329 (via SSI/SPI) |
| Interface de debug | JTAG/SWD via FTDI FT2232 integrado na placa |
| Alimentação | 5 V via conector USB DEBUG |

---

## Estrutura do Repositório

```
libopencm3-lm3s8962/
├── lm3s_blink.c            Exemplo 1: LED blink (GPIO, delay por software)
├── lm3s_button.c           Exemplo 2: Botões + buzzer musical (5 efeitos sonoros)
├── lm3s_can.c              Exemplo 3: CAN bus loopback (acesso directo a registos)
├── Makefile                Makefile principal (compilação, flash, reset)
├── boards.lm3s.mk         Regras de compilação específicas dos exemplos
├── ld.lm3s.basic           Linker script — mapa de memória do LM3S8962
├── cortex-m-generic.ld     Linker script genérico — organização das secções ELF
├── README.md               Este documento
├── LICENSE                 Licença do projecto
├── bin/lm3s/               Directório de saída dos binários (.elf, .bin, .hex)
├── datasheet/              Datasheets e documentação técnica (cópias locais)
└── libopencm3/             Biblioteca libopencm3 (git submodule)
```

---

## Pré-requisitos

### 1. Toolchain GNU ARM Embedded

O compilador cruzado `arm-none-eabi-gcc` é necessário para gerar código
nativo para o processador ARM Cortex-M3.

```bash
# Ubuntu / Debian
sudo apt install gcc-arm-none-eabi binutils-arm-none-eabi

# Fedora
sudo dnf install arm-none-eabi-gcc-cs arm-none-eabi-newlib

# Arch Linux
sudo pacman -S arm-none-eabi-gcc arm-none-eabi-newlib

# macOS (Homebrew)
brew install arm-none-eabi-gcc
```

Verificação:
```bash
arm-none-eabi-gcc --version
```

### 2. OpenOCD (Open On-Chip Debugger)

Ferramenta open-source para gravação e depuração de microcontroladores via
JTAG/SWD.

```bash
# Ubuntu / Debian
sudo apt install openocd

# Fedora
sudo dnf install openocd

# Arch Linux
sudo pacman -S openocd

# macOS
brew install openocd
```

### 3. Git

Necessário para a gestão do submodule da libopencm3.

```bash
sudo apt install git    # Ubuntu / Debian
```

### 4. Permissões USB (Linux)

Para aceder à interface JTAG da placa sem privilégios de superutilizador,
é necessário criar uma regra udev:

```bash
sudo tee /etc/udev/rules.d/99-ek-lm3s8962.rules << 'EOF'
# EK-LM3S8962 — FTDI FT2232 (interface JTAG integrada)
SUBSYSTEM=="usb", ATTRS{idVendor}=="0403", ATTRS{idProduct}=="bcd9", MODE="0666"
SUBSYSTEM=="usb", ATTRS{idVendor}=="0403", ATTRS{idProduct}=="6010", MODE="0666"
EOF
sudo udevadm control --reload-rules
sudo udevadm trigger
```

> Poderá ser necessário desligar e religar o cabo USB após a criação da regra.

---

## Instalação e Compilação

### Passo 1 — Clonar o repositório

```bash
git clone --recursive https://github.com/<utilizador>/libopencm3-lm3s8962.git
cd libopencm3-lm3s8962
```

Caso o repositório tenha sido clonado sem a opção `--recursive`:
```bash
git submodule update --init
```

### Passo 2 — Compilar a biblioteca libopencm3

```bash
# Compilar apenas o target LM3S (mais rápido):
make -C libopencm3 TARGETS=lm3s

# Alternativa — compilar para todos os targets suportados:
make -C libopencm3
```

Este passo gera a biblioteca estática `libopencm3/lib/libopencm3_lm3s.a`.

### Passo 3 — Compilar os exemplos

```bash
make
```

Os binários são gerados no directório `bin/lm3s/`:

| Ficheiro | Tamanho aproximado | Descrição |
| -------- | ------------------ | --------- |
| `lm3s_blink.elf` | ~908 bytes | LED blink |
| `lm3s_button.elf` | ~1604 bytes | Botões + buzzer musical |
| `lm3s_can.elf` | ~1600 bytes | CAN bus loopback |

### Passo 4 — Ligar a placa ao computador

1. Ligar o cabo USB ao conector **DEBUG** (o mais próximo do canto da placa).
2. Verificar a detecção:
   ```bash
   lsusb | grep -i ftdi
   ```
3. Testar a comunicação com o OpenOCD:
   ```bash
   openocd -f board/ek-lm3s8962.cfg -c "init; shutdown"
   ```

### Passo 5 — Gravar o firmware na placa

```bash
make flash-lm3s           # Exemplo 1: LED Blink
make flash-lm3s-button    # Exemplo 2: Botões + Buzzer Musical
make flash-lm3s-can       # Exemplo 3: CAN Bus Loopback
```

O processo de gravação via OpenOCD consiste em:
1. Estabelecer ligação JTAG com o microcontrolador
2. Parar o processador (`reset halt`)
3. Apagar a memória Flash e escrever a nova imagem
4. Verificar a integridade dos dados (`verify_image`)
5. Reiniciar o processador (`reset run`)

---

## Descrição dos Exemplos

### Exemplo 1 — LED Blink (`lm3s_blink.c`)

#### Objectivo

Demonstrar a configuração e controlo básico de um pino GPIO como saída
digital, piscando o LED verde do utilizador (PF0) a uma cadência de
aproximadamente 2 Hz.

#### Funcionamento

1. Activação do clock do Port F através do registo `SYSTEMCONTROL_RCGC2`
   (Run-Mode Clock Gating Control 2), escrevendo o bit 5.
2. Configuração do pino PF0 como saída digital, mediante os registos
   `GPIO_DIR` (direcção) e `GPIO_DEN` (habilitação digital).
3. Ciclo infinito que alterna entre `gpio_set()` e `gpio_clear()`,
   separados por um delay de software baseado em contagem com variável
   `volatile`.

#### Conceitos Abordados

- Activação de clocks de periféricos (clock gating)
- Configuração de GPIO: direcção, habilitação digital
- Delay por software (limitações e dependência do clock)
- Modelo de acesso mascarado a GPIO no LM3S (bit-banding via endereço)

#### Nota sobre o Clock

Este exemplo utiliza o **oscilador interno** do LM3S8962 (~12 MHz), sem
qualquer configuração de PLL. Esta abordagem, embora não permita frequências
elevadas, garante um arranque imediato e fiável do processador.

```bash
make flash-lm3s
```

---

### Exemplo 2 — Botões + Buzzer Musical (`lm3s_button.c`)

#### Objectivo

Demonstrar a leitura de entradas digitais (5 botões de navegação) e a geração
de sinais acústicos por software, transformando o buzzer piezoelétrico da placa
num sintetizador monofónico de ondas quadradas capaz de reproduzir melodias e
efeitos sonoros.

#### Princípio de Funcionamento Acústico

O buzzer piezoelétrico ligado ao pino PG1 vibra mecanicamente em resposta a
variações de tensão. Alternando rapidamente o pino entre nível lógico alto e
baixo, gera-se uma **onda quadrada** cuja frequência fundamental determina a
nota musical percepcionada.

A relação entre a frequência desejada e o valor de meio-período utilizado no
delay é dada por:

```
T_half = (f_clock / 2) / (f_nota × N_ciclos)
```

Onde `f_clock` é a frequência do oscilador (~12 MHz), `f_nota` é a
frequência da nota musical (e.g. 440 Hz para o Lá4) e `N_ciclos` é o
número de ciclos de processador por iteração do loop de delay (~3 ciclos).

#### Notas Musicais Implementadas

O código define constantes de meio-período para 13 notas nas oitavas 4 e 5:

| Nota | Frequência (Hz) | Constante | Meio-período |
| ---- | --------------- | --------- | ------------ |
| Dó4  | 262 | `NOTE_C4` | 7634 |
| Ré4  | 294 | `NOTE_D4` | 6803 |
| Mi4  | 330 | `NOTE_E4` | 6061 |
| Fá4  | 349 | `NOTE_F4` | 5727 |
| Sol4 | 392 | `NOTE_G4` | 5102 |
| Lá4  | 440 | `NOTE_A4` | 4545 |
| Si4  | 494 | `NOTE_B4` | 4049 |
| Dó5  | 523 | `NOTE_C5` | 3822 |
| Ré5  | 587 | `NOTE_D5` | 3405 |
| Mi5  | 659 | `NOTE_E5` | 3034 |
| Fá5  | 698 | `NOTE_F5` | 2863 |
| Sol5 | 784 | `NOTE_G5` | 2551 |
| Lá5  | 880 | `NOTE_A5` | 2273 |

As melodias são representadas como arrays da estrutura `note_t`, que combina
o meio-período com uma duração relativa (semicolcheia, colcheia, semínima,
mínima ou semibreve).

#### Mapeamento dos Botões

| Botão | Pino | Efeito Sonoro |
| ----- | ---- | ------------- |
| SELECT | PF1 | Melodia do *Super Mario Bros* (tema principal) |
| UP | PE0 | Sirene (varrimento de frequência ascendente e descendente) |
| DOWN | PE1 | Campainha (*ding-dong*: Mi5 seguido de Dó5) |
| LEFT | PE2 | Escala de Dó Maior (ascendente e descendente) |
| RIGHT | PE3 | Alarme (5 bips rápidos em Lá5) |

#### Conceitos Abordados

- Leitura de entradas digitais com resistência pull-up interna (`GPIO_PUR`)
- Debounce de botões (espera pela libertação do botão)
- Geração de ondas quadradas por bit-banging em GPIO
- Representação de melodias como estruturas de dados (arrays de notas)
- Sincronização visual: o LED pisca ao ritmo de cada nota

```bash
make flash-lm3s-button
```

---

### Exemplo 3 — CAN Bus Loopback (`lm3s_can.c`)

#### Objectivo

Demonstrar a configuração e utilização do controlador CAN 2.0 A/B integrado
no LM3S8962 através de acesso directo a registos, realizando um auto-teste
(*loopback*) que dispensa a ligação de um segundo nó CAN.

#### Arquitectura do Controlador CAN

O módulo CAN do LM3S8962 baseia-se no IP **Bosch C_CAN** e apresenta as
seguintes características:

- Suporte a CAN 2.0 A (identificadores de 11 bits) e 2.0 B (29 bits)
- 32 Message Objects com filtros de aceitação individuais
- Duas interfaces de acesso (IF1 e IF2) para comunicação com a Message RAM
- Modos de teste: loopback, silent, basic

#### Configuração do Bit Timing

O bit timing é calculado para uma taxa de 500 kbit/s, assumindo um clock
de sistema de 50 MHz:

```
BitRate = f_SYS / (Prescaler × (1 + TSEG1 + TSEG2))
        = 50 000 000 / (5 × (1 + 12 + 7))
        = 50 000 000 / 100
        = 500 000 bit/s = 500 kbit/s
```

| Parâmetro | Valor | Registo |
| --------- | ----- | ------- |
| Prescaler (BRP) | 5 | bits [5:0] = 4 (BRP−1) |
| TSEG1 | 12 | bits [11:8] = 11 (TSEG1−1) |
| TSEG2 | 7 | bits [14:12] = 6 (TSEG2−1) |
| SJW | 4 | bits [7:6] = 3 (SJW−1) |
| Sample Point | 65% | (1+TSEG1)/(1+TSEG1+TSEG2) |

#### Protocolo de Teste

1. O **Message Object 1** é configurado como transmissor (TX), com
   identificador CAN standard 0x100 e 4 bytes de dados.
2. O **Message Object 2** é configurado como receptor (RX), com filtro
   de aceitação exacto para o ID 0x100.
3. Em modo **loopback**, o sinal TX é ligado internamente ao RX, permitindo
   a verificação completa da cadeia de transmissão/recepção.
4. O LED indica o resultado: pisca rápido (sucesso), pisca lento (erro de
   dados), apagado (sem resposta).

#### Conceitos Abordados

- Acesso directo a registos com `MMIO32()` (quando a HAL não cobre o periférico)
- Configuração de bit timing em CAN (prescaler, segmentos de tempo, SJW)
- Message Objects: configuração de TX, RX e filtros de aceitação
- Modo loopback para validação sem hardware externo
- Utilização de funções alternativas em pinos GPIO (`GPIO_AFSEL`)

```bash
make flash-lm3s-can
```

---

## Mapeamento de Pinos (Pinout)

### LEDs, Botões e Buzzer

| Pino | Função | Configuração |
| ---- | ------ | ------------ |
| PF0 | User LED (verde) | Saída digital, active HIGH |
| PF1 | Botão SELECT | Entrada digital, active LOW, pull-up interno |
| PE0 | Botão UP | Entrada digital, active LOW, pull-up interno |
| PE1 | Botão DOWN | Entrada digital, active LOW, pull-up interno |
| PE2 | Botão LEFT | Entrada digital, active LOW, pull-up interno |
| PE3 | Botão RIGHT | Entrada digital, active LOW, pull-up interno |
| PG1 | Buzzer piezoelétrico | Saída digital, onda quadrada para gerar som |

### CAN Bus

| Pino | Função | Notas |
| ---- | ------ | ----- |
| PD0 | CAN0RX | Entrada, via transceiver SN65HVD232 on-board |
| PD1 | CAN0TX | Saída (8 mA drive), via transceiver SN65HVD232 |

O transceiver SN65HVD232 converte os sinais lógicos single-ended do
microcontrolador em sinais diferenciais (CAN_H / CAN_L) acessíveis no
conector **J4** da placa.

### OLED Display (referência)

| Pino | Função | Notas |
| ---- | ------ | ----- |
| PA2 | SSI0CLK | Clock SPI (até 3.5 MHz) |
| PA3 | SSI0FSS | Chip Select (active LOW) |
| PA5 | SSI0TX | MOSI (dados para o display) |
| PH3 | OLED_C/D | Selecção Command/Data |
| PC6 | OLED_EN | Power enable (active HIGH) |

> O display OLED (controlador SSD1329) não é utilizado nos presentes exemplos
> por ausência de driver SSI/SPI na libopencm3 para a família LM3S.

### Conectores

| Conector | Função |
| -------- | ------ |
| USB DEBUG | Alimentação (5 V) + interface JTAG (FTDI FT2232) |
| USB DEV | USB device (não utilizado nestes exemplos) |
| J4 | Barramento CAN (CAN_H, CAN_L, GND) |
| J1–J2 | Expansion headers (GPIOs adicionais) |

---

## Arquitectura do Sistema de Build

### Fluxo de Compilação

```
Código-fonte (.c)  ──┐
                      │    arm-none-eabi-gcc          objcopy
                      ├──→ Compilação + Ligação ────→ Conversão de formato
libopencm3_lm3s.a ───┘    (.c → .elf)                (.elf → .bin, .hex)
                                ↑
                     ld.lm3s.basic (mapa de memória)
                     cortex-m-generic.ld (secções ELF)
```

### Flags de Compilação

| Flag | Significado |
| ---- | ----------- |
| `-mcpu=cortex-m3` | Gera código para o processador ARM Cortex-M3 |
| `-mthumb` | Utiliza o conjunto de instruções Thumb-2 |
| `-msoft-float` | Emulação de vírgula flutuante (o LM3S8962 não dispõe de FPU) |
| `-Os` | Optimização orientada ao tamanho do binário |
| `-nostartfiles` | Utiliza o startup code da libopencm3 |
| `-std=c11` | Conformidade com a norma ISO C11 |
| `-ffunction-sections` | Cada função numa secção ELF separada (permite *garbage collection*) |
| `-fdata-sections` | Cada variável numa secção ELF separada |
| `-DLM3S8962` | Define a macro do microcontrolador para a libopencm3 |

### Linker Scripts

O sistema de ligação utiliza dois ficheiros complementares:

**`ld.lm3s.basic`** — Define o mapa de memória do LM3S8962:
- **Flash** (region `rom`): 256 KB a partir de `0x00000000`
- **RAM** (region `ram`): 64 KB a partir de `0x20000000`

**`cortex-m-generic.ld`** — Fornecido pela libopencm3, organiza as secções ELF:
- `.text` → Flash (código executável e constantes)
- `.data` → RAM (variáveis inicializadas, copiadas da Flash durante o boot)
- `.bss` → RAM (variáveis não inicializadas, preenchidas a zero)
- Stack Pointer → Topo da RAM

---

## Notas Técnicas e Limitações

### Oscilador Interno vs. PLL

Os exemplos de GPIO (blink e button) utilizam o **oscilador interno** do
LM3S8962, que opera a aproximadamente 12 MHz. Esta decisão deve-se à
instabilidade observada na função `rcc_clock_setup_in_xtal_8mhz_out_50mhz()`
da libopencm3, que provoca o bloqueio do processador na placa EK-LM3S8962.

Consequências desta limitação:
- Os delays por software são calibrados empiricamente para ~12 MHz
- As frequências musicais no exemplo do buzzer são aproximações
- O exemplo CAN mantém a inicialização do PLL (necessária para o bit timing
  preciso) e poderá requerer verificação adicional

### Ausência de `gpio_toggle()` para LM3S

A libopencm3 **não disponibiliza** a função `gpio_toggle()` para a família
LM3S. O modelo de acesso mascarado a GPIO desta família (onde o endereço
codifica a máscara de bits) torna a operação XOR problemática. Os exemplos
utilizam `gpio_set()` e `gpio_clear()` como alternativa fiável.

### Acesso Directo a Registos

Para periféricos não cobertos pela libopencm3 (caso do CAN), os registos
são acedidos directamente através da macro `MMIO32()`, que realiza um cast
para ponteiro `volatile uint32_t *` no endereço de memória especificado.
Os endereços e valores dos campos são extraídos directamente do datasheet
do LM3S8962 (capítulo 17 para o CAN).

---

## Resolução de Problemas

### O LED não pisca após gravação

1. Verificar que o cabo USB está ligado ao conector **DEBUG** (não ao USB Device)
2. Executar um reset: `make reset-lm3s`
3. Desligar e religar o cabo USB
4. Confirmar a detecção da placa: `lsusb | grep -i ftdi`

### Erro "Timeout during WAIT recovery"

Este erro surge quando o OpenOCD perde comunicação com o processador após
o reset. Frequentemente, o firmware já foi gravado com sucesso.

```bash
# Procedimento de recuperação:
# 1. Desligar e religar o cabo USB
# 2. Executar:
make reset-lm3s
make flash-lm3s
```

### Erro "Error: libusb_open() failed"

Indica ausência de permissões USB. Consultar a secção
[Permissões USB](#4-permissões-usb-linux).

### Erro "Error: no device found"

1. Verificar a ligação física do cabo USB
2. Confirmar detecção: `lsusb | grep -i ftdi`
3. Poderá ser necessário instalar drivers FTDI adicionais

### Compilação falha com "libopencm3_lm3s.a: No such file"

A biblioteca ainda não foi compilada:
```bash
make -C libopencm3 TARGETS=lm3s
```

### "No rule to make target"

Ao adicionar um novo ficheiro-fonte, é necessário criar as regras de
compilação correspondentes em `boards.lm3s.mk` e os targets de flash
no `Makefile`.

---

## Referências Bibliográficas

### Documentação do Fabricante

1. Texas Instruments, *LM3S8962 Microcontroller Data Sheet*, SPMS100F.
   Disponível em: https://www.ti.com/lit/ds/symlink/lm3s8962.pdf

2. Texas Instruments, *EK-LM3S8962 Evaluation Board User's Guide*, SPMU032A.
   Disponível em: https://www.ti.com/lit/ug/spmu032a/spmu032a.pdf

3. Texas Instruments, *StellarisWare Peripheral Driver Library — User's Guide*.
   Disponível em: https://www.ti.com/tool/SW-LM3S

### Documentação do Processador

4. ARM Limited, *Cortex-M3 Technical Reference Manual*, DDI0337.
   Disponível em: https://developer.arm.com/documentation/ddi0337/latest/

### Ferramentas e Bibliotecas

5. libopencm3 Project, *libopencm3 — Open-source firmware library for ARM Cortex-M*.
   Repositório: https://github.com/libopencm3/libopencm3
   Documentação LM3S: https://libopencm3.org/docs/latest/lm3s/html/modules.html

6. OpenOCD Project, *Open On-Chip Debugger*.
   Disponível em: https://openocd.org/

7. ARM Limited, *GNU Arm Embedded Toolchain*.
   Disponível em: https://developer.arm.com/downloads/-/gnu-rm

### Exemplos e Recursos Complementares

8. libopencm3 Project, *libopencm3-examples*.
   Repositório: https://github.com/libopencm3/libopencm3-examples

9. Robert Bosch GmbH, *C_CAN User's Manual* — Referência para o IP do
   controlador CAN utilizado na família LM3S.
