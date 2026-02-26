// LM3S8962 Evaluation Board - Button + LED
// LED: PF0 (User LED)
// Button: PF1 (User Button SELECT na board)

#include <libopencm3/lm3s/rcc.h>
#include <libopencm3/lm3s/gpio.h>
#include <libopencm3/lm3s/systemcontrol.h>

#define LED_PORT GPIOF
#define LED_PIN GPIO0

#define SOUND_PORT GPIOG
#define SOUND_PIN GPIO1

#define BUTTON_PORT GPIOF
#define BUTTON_PIN GPIO1

static void clock_setup(void) {
	// Configura clock para 50MHz
	rcc_clock_setup_in_xtal_8mhz_out_50mhz();
}

static void gpio_setup(void) {
	// Habilita clock da porta F (bit 5) e porta G (bit 6)
	SYSTEMCONTROL_RCGC2 |= (1 << 5) | (1 << 6);
	
	// Delay para estabilizar
	for (volatile int i = 0; i < 100; i++);
	
	// LED como saída (PF0)
	GPIO_DIR(LED_PORT) |= LED_PIN;    // Saída
	GPIO_DEN(LED_PORT) |= LED_PIN;    // Digital enable
	gpio_clear(LED_PORT, LED_PIN);

	// Buzzer como saída (PG1)
	GPIO_DIR(SOUND_PORT) |= SOUND_PIN;    // Saída
	GPIO_DEN(SOUND_PORT) |= SOUND_PIN;    // Digital enable
	gpio_clear(SOUND_PORT, SOUND_PIN);

	// Botão como entrada com pull-up (PF1)
	GPIO_DIR(BUTTON_PORT) &= ~BUTTON_PIN;  // Entrada
	GPIO_DEN(BUTTON_PORT) |= BUTTON_PIN;   // Digital enable
	GPIO_PUR(BUTTON_PORT) |= BUTTON_PIN;   // Pull-up resistor
}

int main(void) {
	clock_setup();
	gpio_setup();

	while(1) {
		// Botão pressionado = nível baixo (pull-up ativo)
		// gpio_get retorna o valor do bit
		if (GPIO_DATA(BUTTON_PORT)[BUTTON_PIN] == 0) {
			gpio_set(LED_PORT, LED_PIN);   // LED aceso
			gpio_set(SOUND_PORT, SOUND_PIN); // Som ativado
		} else {
			gpio_clear(LED_PORT, LED_PIN); // LED apagado
			gpio_clear(SOUND_PORT, SOUND_PIN); // Som desativado
		}
		
		// Pequeno delay para permitir JTAG funcionar
		for (volatile int i = 0; i < 1000; i++);
	}

	return 0;
}
