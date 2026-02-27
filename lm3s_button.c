/*
 * LM3S8962 Evaluation Board — Botões + LED + Buzzer Musical
 *
 * Demonstra a leitura dos 5 botões de navegação da placa, o controlo
 * do LED (PF0) e a geração de sons/melodias no buzzer piezo (PG1).
 *
 * Hardware (conforme EK-LM3S8962 User's Guide):
 *   PF0 — User LED (verde, active HIGH)
 *   PF1 — Botão SELECT (active LOW, pull-up interno)
 *   PE0 — Botão UP     (active LOW, pull-up interno)
 *   PE1 — Botão DOWN   (active LOW, pull-up interno)
 *   PE2 — Botão LEFT   (active LOW, pull-up interno)
 *   PE3 — Botão RIGHT  (active LOW, pull-up interno)
 *   PG1 — Speaker/Buzzer piezoelétrico
 *
 * Comportamento:
 *   SELECT → Toca melodia "Super Mario" + LED pisca ao ritmo
 *   UP     → Toca sirene (frequência sobe e desce)
 *   DOWN   → Toca "doorbell" (ding-dong)
 *   LEFT   → Toca escala musical (Dó-Ré-Mi-Fá-Sol-Lá-Si-Dó)
 *   RIGHT  → Toca alarme (bip-bip-bip rápido)
 *   Nenhum → Silêncio
 *
 * Como funciona o som:
 *   O buzzer piezo vibra quando alternamos HIGH/LOW num pino GPIO.
 *   A frequência do som depende da velocidade de alternância:
 *     - 440 Hz (Lá4) → meio-período ≈ 1136 µs
 *     - 523 Hz (Dó5) → meio-período ≈ 956 µs
 *   O "delay" entre cada toggle define a nota musical.
 *
 * Referências:
 *   - LM3S8962 Datasheet, capítulo 9 (GPIO)
 *   - EK-LM3S8962 Evaluation Board User's Guide, Tabela 2-2
 */

#include <libopencm3/lm3s/gpio.h>
#include <libopencm3/lm3s/systemcontrol.h>

/* ------------------------------------------------------------------ */
/*  Definições de hardware                                            */
/* ------------------------------------------------------------------ */

/* LED */
#define LED_PORT     GPIOF
#define LED_PIN      GPIO0    /* PF0 */

/* Buzzer */
#define BUZZER_PORT  GPIOG
#define BUZZER_PIN   GPIO1    /* PG1 */

/* Botões (todos active LOW com pull-up) */
#define BTN_SEL_PORT GPIOF
#define BTN_SEL_PIN  GPIO1    /* PF1 — SELECT */

#define BTN_NAV_PORT GPIOE
#define BTN_UP_PIN   GPIO0    /* PE0 — UP    */
#define BTN_DOWN_PIN GPIO1    /* PE1 — DOWN  */
#define BTN_LEFT_PIN GPIO2    /* PE2 — LEFT  */
#define BTN_RIGHT_PIN GPIO3  /* PE3 — RIGHT */
#define BTN_NAV_ALL  (BTN_UP_PIN | BTN_DOWN_PIN | BTN_LEFT_PIN | BTN_RIGHT_PIN)

/* Bits de clock em RCGC2 */
#define RCGC2_PORTE  (1 << 4)
#define RCGC2_PORTF  (1 << 5)
#define RCGC2_PORTG  (1 << 6)

/* ------------------------------------------------------------------ */
/*  Notas musicais                                                    */
/* ------------------------------------------------------------------ */

/*
 * Valores de meio-período em contagens de delay para cada nota.
 * Calibrados para o oscilador interno (~12 MHz sem PLL).
 *
 * Frequências standard (oitava 4 e 5):
 *   Dó4=262Hz  Ré4=294Hz  Mi4=330Hz  Fá4=349Hz
 *   Sol4=392Hz Lá4=440Hz  Si4=494Hz  Dó5=523Hz
 *   Ré5=587Hz  Mi5=659Hz  Fá5=698Hz  Sol5=784Hz
 *
 * half_period ≈ (clock / 2) / frequência / loop_cycles
 * Com ~12 MHz e ~3 ciclos por iteração:
 *   half_period ≈ 6_000_000 / freq / 3 ≈ 2_000_000 / freq
 */
#define NOTE_PAUSE  0       /* Silêncio                  */
#define NOTE_C4     7634    /* Dó4   262 Hz              */
#define NOTE_D4     6803    /* Ré4   294 Hz              */
#define NOTE_E4     6061    /* Mi4   330 Hz              */
#define NOTE_F4     5727    /* Fá4   349 Hz              */
#define NOTE_G4     5102    /* Sol4  392 Hz              */
#define NOTE_A4     4545    /* Lá4   440 Hz (referência) */
#define NOTE_B4     4049    /* Si4   494 Hz              */
#define NOTE_C5     3822    /* Dó5   523 Hz              */
#define NOTE_D5     3405    /* Ré5   587 Hz              */
#define NOTE_E5     3034    /* Mi5   659 Hz              */
#define NOTE_F5     2863    /* Fá5   698 Hz              */
#define NOTE_G5     2551    /* Sol5  784 Hz              */
#define NOTE_A5     2273    /* Lá5   880 Hz              */

/* Durações (em unidades relativas, 1 = semicolcheia) */
#define DUR_16TH    1       /* Semicolcheia              */
#define DUR_8TH     2       /* Colcheia                  */
#define DUR_QUARTER 4       /* Semínima (1 tempo)        */
#define DUR_HALF    8       /* Mínima (2 tempos)         */
#define DUR_WHOLE   16      /* Semibreve (4 tempos)      */

/* ------------------------------------------------------------------ */
/*  Estrutura de uma nota musical                                     */
/* ------------------------------------------------------------------ */

typedef struct {
	uint16_t half_period;   /* Meio-período (0 = silêncio)   */
	uint8_t  duration;      /* Duração relativa              */
} note_t;

/* Marcador de fim de melodia */
#define MELODY_END  { 0, 0 }

/* ------------------------------------------------------------------ */
/*  Delay por software                                                */
/* ------------------------------------------------------------------ */

static void delay(volatile uint32_t count) {
	while (count--) {
		__asm__("nop");
	}
}

/* ------------------------------------------------------------------ */
/*  Leitura de botões (sem debounce pesado para ser responsivo)       */
/* ------------------------------------------------------------------ */

static int button_pressed(uint32_t port, uint32_t pin) {
	return (GPIO_DATA(port)[pin] == 0);
}

/* ------------------------------------------------------------------ */
/*  Configuração do sistema                                           */
/* ------------------------------------------------------------------ */

static void gpio_setup(void) {
	/* Habilitar clocks: Port E, F, G */
	SYSTEMCONTROL_RCGC2 |= RCGC2_PORTE | RCGC2_PORTF | RCGC2_PORTG;
	delay(100);

	/* --- LED (PF0): saída digital --- */
	GPIO_DIR(LED_PORT) |= LED_PIN;
	GPIO_DEN(LED_PORT) |= LED_PIN;
	gpio_clear(LED_PORT, LED_PIN);

	/* --- Buzzer (PG1): saída digital --- */
	GPIO_DIR(BUZZER_PORT) |= BUZZER_PIN;
	GPIO_DEN(BUZZER_PORT) |= BUZZER_PIN;
	gpio_clear(BUZZER_PORT, BUZZER_PIN);

	/* --- Botão SELECT (PF1): entrada com pull-up --- */
	GPIO_DIR(BTN_SEL_PORT) &= ~BTN_SEL_PIN;
	GPIO_DEN(BTN_SEL_PORT) |= BTN_SEL_PIN;
	GPIO_PUR(BTN_SEL_PORT) |= BTN_SEL_PIN;

	/* --- Botões de navegação (PE0-PE3): entradas com pull-up --- */
	GPIO_DIR(BTN_NAV_PORT) &= ~BTN_NAV_ALL;
	GPIO_DEN(BTN_NAV_PORT) |= BTN_NAV_ALL;
	GPIO_PUR(BTN_NAV_PORT) |= BTN_NAV_ALL;
}

/* ------------------------------------------------------------------ */
/*  Tocar uma nota durante um certo tempo                             */
/* ------------------------------------------------------------------ */

/*
 * Toca uma nota com a frequência definida pelo half_period,
 * durante duration_ms ciclos de base (~60 ms por unidade).
 *
 * Se half_period == 0, faz silêncio (pausa).
 */
static void play_tone(uint16_t half_period, uint32_t duration_units) {
	if (half_period == 0) {
		/* Pausa: silêncio */
		gpio_clear(BUZZER_PORT, BUZZER_PIN);
		delay(duration_units * 300000);
		return;
	}

	/*
	 * Número de ciclos completos a gerar:
	 * Cada unidade de duração ≈ 60 ms.
	 * Ciclos = duração_total / período_completo
	 *        ≈ (duration_units × 300000) / (half_period × 2)
	 */
	uint32_t cycles = (duration_units * 300000) / (half_period * 2);

	for (uint32_t i = 0; i < cycles; i++) {
		gpio_set(BUZZER_PORT, BUZZER_PIN);
		delay(half_period);
		gpio_clear(BUZZER_PORT, BUZZER_PIN);
		delay(half_period);
	}
}

/*
 * Toca uma melodia completa (array de notas terminado por MELODY_END).
 * Liga o LED durante cada nota e apaga nas pausas.
 */
static void play_melody(const note_t *melody) {
	for (int i = 0; melody[i].duration != 0; i++) {
		if (melody[i].half_period != NOTE_PAUSE) {
			gpio_set(LED_PORT, LED_PIN);
		} else {
			gpio_clear(LED_PORT, LED_PIN);
		}
		play_tone(melody[i].half_period, melody[i].duration);
		/* Pequena pausa entre notas para articulação */
		gpio_clear(BUZZER_PORT, BUZZER_PIN);
		delay(15000);
	}
	gpio_clear(LED_PORT, LED_PIN);
}

/* ------------------------------------------------------------------ */
/*  Efeitos sonoros                                                   */
/* ------------------------------------------------------------------ */

/*
 * Sirene: a frequência sobe e desce continuamente.
 * Efeito de "ambulância".
 */
static void play_siren(void) {
	/* Subir: grave → agudo */
	for (uint16_t hp = 8000; hp > 2000; hp -= 200) {
		play_tone(hp, 1);
	}
	/* Descer: agudo → grave */
	for (uint16_t hp = 2000; hp < 8000; hp += 200) {
		play_tone(hp, 1);
	}
}

/*
 * Alarme: bip-bip-bip rápido e agudo.
 */
static void play_alarm(void) {
	for (int i = 0; i < 5; i++) {
		gpio_set(LED_PORT, LED_PIN);
		play_tone(NOTE_A5, DUR_8TH);   /* Bip agudo */
		gpio_clear(LED_PORT, LED_PIN);
		play_tone(NOTE_PAUSE, DUR_8TH); /* Silêncio  */
	}
}

/*
 * Doorbell: ding-dong clássico.
 * Duas notas: Mi5 (aguda) seguida de Dó5 (mais grave).
 */
static void play_doorbell(void) {
	gpio_set(LED_PORT, LED_PIN);
	play_tone(NOTE_E5, DUR_HALF);      /* Ding */
	gpio_clear(LED_PORT, LED_PIN);
	play_tone(NOTE_PAUSE, DUR_16TH);   /* Pequena pausa */
	gpio_set(LED_PORT, LED_PIN);
	play_tone(NOTE_C5, DUR_WHOLE);     /* Dong (mais longo) */
	gpio_clear(LED_PORT, LED_PIN);
}

/* ------------------------------------------------------------------ */
/*  Melodias                                                          */
/* ------------------------------------------------------------------ */

/*
 * Escala de Dó Maior: Dó-Ré-Mi-Fá-Sol-Lá-Si-Dó (subindo e descendo)
 */
static const note_t scale[] = {
	{ NOTE_C4, DUR_QUARTER },
	{ NOTE_D4, DUR_QUARTER },
	{ NOTE_E4, DUR_QUARTER },
	{ NOTE_F4, DUR_QUARTER },
	{ NOTE_G4, DUR_QUARTER },
	{ NOTE_A4, DUR_QUARTER },
	{ NOTE_B4, DUR_QUARTER },
	{ NOTE_C5, DUR_HALF    },
	{ NOTE_PAUSE, DUR_8TH },
	/* Descer */
	{ NOTE_C5, DUR_QUARTER },
	{ NOTE_B4, DUR_QUARTER },
	{ NOTE_A4, DUR_QUARTER },
	{ NOTE_G4, DUR_QUARTER },
	{ NOTE_F4, DUR_QUARTER },
	{ NOTE_E4, DUR_QUARTER },
	{ NOTE_D4, DUR_QUARTER },
	{ NOTE_C4, DUR_HALF    },
	MELODY_END
};

/*
 * Super Mario Bros — tema principal (simplificado)
 *
 *   Mi Mi _ Mi _ Dó Mi _ Sol _ _ _ Sol
 */
static const note_t mario[] = {
	{ NOTE_E5, DUR_8TH     },
	{ NOTE_E5, DUR_8TH     },
	{ NOTE_PAUSE, DUR_8TH  },
	{ NOTE_E5, DUR_8TH     },
	{ NOTE_PAUSE, DUR_8TH  },
	{ NOTE_C5, DUR_8TH     },
	{ NOTE_E5, DUR_QUARTER },
	{ NOTE_G5, DUR_QUARTER },
	{ NOTE_PAUSE, DUR_QUARTER },
	{ NOTE_G4, DUR_QUARTER },
	{ NOTE_PAUSE, DUR_QUARTER },
	/* Parte 2 */
	{ NOTE_C5, DUR_QUARTER },
	{ NOTE_PAUSE, DUR_8TH  },
	{ NOTE_G4, DUR_QUARTER },
	{ NOTE_PAUSE, DUR_8TH  },
	{ NOTE_E4, DUR_QUARTER },
	{ NOTE_PAUSE, DUR_8TH  },
	{ NOTE_A4, DUR_QUARTER },
	{ NOTE_B4, DUR_QUARTER },
	{ NOTE_PAUSE, DUR_16TH },
	{ NOTE_A4, DUR_QUARTER },
	/* Parte 3 */
	{ NOTE_G4, DUR_8TH     },
	{ NOTE_E5, DUR_8TH     },
	{ NOTE_G5, DUR_8TH     },
	{ NOTE_A5, DUR_QUARTER },
	{ NOTE_F5, DUR_8TH     },
	{ NOTE_G5, DUR_8TH     },
	{ NOTE_PAUSE, DUR_8TH  },
	{ NOTE_E5, DUR_QUARTER },
	{ NOTE_C5, DUR_8TH     },
	{ NOTE_D5, DUR_8TH     },
	{ NOTE_B4, DUR_QUARTER },
	MELODY_END
};

/* ------------------------------------------------------------------ */
/*  Programa principal                                                */
/* ------------------------------------------------------------------ */

int main(void) {
	gpio_setup();

	while (1) {
		/* --- SELECT: Super Mario --- */
		if (button_pressed(BTN_SEL_PORT, BTN_SEL_PIN)) {
			play_melody(mario);
			/* Esperar que o botão seja largado */
			while (button_pressed(BTN_SEL_PORT, BTN_SEL_PIN));
		}
		/* --- UP: Sirene --- */
		else if (button_pressed(BTN_NAV_PORT, BTN_UP_PIN)) {
			play_siren();
		}
		/* --- DOWN: Doorbell (ding-dong) --- */
		else if (button_pressed(BTN_NAV_PORT, BTN_DOWN_PIN)) {
			play_doorbell();
			while (button_pressed(BTN_NAV_PORT, BTN_DOWN_PIN));
		}
		/* --- LEFT: Escala musical --- */
		else if (button_pressed(BTN_NAV_PORT, BTN_LEFT_PIN)) {
			play_melody(scale);
			while (button_pressed(BTN_NAV_PORT, BTN_LEFT_PIN));
		}
		/* --- RIGHT: Alarme bip-bip --- */
		else if (button_pressed(BTN_NAV_PORT, BTN_RIGHT_PIN)) {
			play_alarm();
		}
		/* --- Nenhum botão: silêncio --- */
		else {
			gpio_clear(LED_PORT, LED_PIN);
			gpio_clear(BUZZER_PORT, BUZZER_PIN);
		}

		delay(10000);
	}

	return 0;
}
