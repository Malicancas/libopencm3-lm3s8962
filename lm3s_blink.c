// LM3S8962 Evaluation Board - LED Blink
// LED: PF0 (User LED na placa)
// Versão simplificada usando clock interno

#include <libopencm3/cm3/common.h>
#include <libopencm3/lm3s/memorymap.h>

// Registradores de System Control
#define SYSCTL_RCGC2_R      (*((volatile uint32_t *)0x400FE108))

// Base GPIO Port F
#define GPIO_PORTF_BASE     0x40025000
#define GPIO_PORTF_DATA_R   (*((volatile uint32_t *)(GPIO_PORTF_BASE + 0x3FC)))
#define GPIO_PORTF_DIR_R    (*((volatile uint32_t *)(GPIO_PORTF_BASE + 0x400)))
#define GPIO_PORTF_DEN_R    (*((volatile uint32_t *)(GPIO_PORTF_BASE + 0x51C)))

// LED no PF0
#define LED_PIN (1 << 0)

// Delay simples
static void delay(uint32_t count) {
	for (volatile uint32_t i = 0; i < count; i++) {
		__asm__("nop");
	}
}

int main(void) {
	// 1. Habilita clock para GPIO Port F (bit 5)
	SYSCTL_RCGC2_R |= (1 << 5);
	
	// 2. Aguarda clock estabilizar
	delay(10000);
	
	// 3. Configura PF0 como saída
	GPIO_PORTF_DIR_R |= LED_PIN;
	
	// 4. Habilita função digital em PF0
	GPIO_PORTF_DEN_R |= LED_PIN;
	
	// 5. Loop principal - pisca LED
	while(1) {
		// Liga LED
		GPIO_PORTF_DATA_R |= LED_PIN;
		delay(1000000);
		
		// Desliga LED
		GPIO_PORTF_DATA_R &= ~LED_PIN;
		delay(1000000);
	}
	
	return 0;
}
