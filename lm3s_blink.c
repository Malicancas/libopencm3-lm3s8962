/*
 * LM3S8962 Evaluation Board — LED Blink
 *
 * Exemplo básico: pisca o LED do utilizador (PF0) a ~2 Hz.
 * Usa o oscilador interno (sem PLL) para máxima simplicidade.
 *
 * Hardware:
 *   PF0 — User LED (verde, active HIGH na EK-LM3S8962)
 *
 * Referências:
 *   - LM3S8962 Datasheet (ds-lm3s8962.pdf), capítulo 9 (GPIO)
 *   - EK-LM3S8962 Evaluation Board User's Guide
 */

#include <libopencm3/lm3s/gpio.h>
#include <libopencm3/lm3s/systemcontrol.h>

/* ------------------------------------------------------------------ */
/*  Definições de hardware                                            */
/* ------------------------------------------------------------------ */

#define LED_PORT    GPIOF   /* Port F */
#define LED_PIN     GPIO0   /* PF0    */

/* Bit do Port F no registo RCGC2 (Run-Mode Clock Gating Control 2) */
#define RCGC2_PORTF (1 << 5)

/* ------------------------------------------------------------------ */
/*  Delay por software                                                */
/* ------------------------------------------------------------------ */

/*
 * Delay simples baseado em contagem.
 * Não é preciso (depende da velocidade do clock e optimizações),
 * mas é suficiente para piscar um LED.
 */
static void delay(volatile uint32_t count) {
	while (count--) {
		__asm__("nop");
	}
}

/* ------------------------------------------------------------------ */
/*  Configuração dos GPIOs                                            */
/* ------------------------------------------------------------------ */

static void gpio_setup(void) {
	/* Habilitar o clock do Port F (RCGC2, bit 5) */
	SYSTEMCONTROL_RCGC2 |= RCGC2_PORTF;

	/*
	 * Delay obrigatório após ligar o clock de um periférico.
	 * O datasheet recomenda pelo menos uma instrução entre a escrita
	 * no RCGC e o primeiro acesso ao periférico.
	 */
	delay(100);

	/* PF0 como saída digital */
	GPIO_DIR(LED_PORT) |= LED_PIN;   /* Direcção = saída         */
	GPIO_DEN(LED_PORT) |= LED_PIN;   /* Habilitar função digital */

	/* Garantir que o LED começa desligado */
	gpio_clear(LED_PORT, LED_PIN);
}

/* ------------------------------------------------------------------ */
/*  Programa principal                                                */
/* ------------------------------------------------------------------ */

int main(void) {
	gpio_setup();

	/*
	 * Loop infinito: pisca o LED a ~2 Hz
	 * Usa gpio_set/gpio_clear do libopencm3.
	 */
	while (1) {
		gpio_set(LED_PORT, LED_PIN);     /* Liga LED  */
		delay(500000);
		gpio_clear(LED_PORT, LED_PIN);   /* Desliga LED */
		delay(500000);
	}

	return 0;
}
