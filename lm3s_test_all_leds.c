// LM3S8962 - Testa TODOS os pinos possíveis de LED
// Pisca sequencialmente para identificar qual LED funciona

#include <libopencm3/cm3/common.h>

// Registradores de System Control
#define SYSCTL_RCGC2_R (*((volatile uint32_t *)0x400FE108))

// Portas GPIO
#define GPIOA_BASE 0x40004000
#define GPIOB_BASE 0x40005000
#define GPIOC_BASE 0x40006000
#define GPIOD_BASE 0x40007000
#define GPIOE_BASE 0x40008000
#define GPIOF_BASE 0x40025000
#define GPIOG_BASE 0x40026000

#define GPIO_DATA_OFFSET   0x3FC
#define GPIO_DIR_OFFSET    0x400
#define GPIO_DEN_OFFSET    0x51C

static void delay(uint32_t count) {
	for (volatile uint32_t i = 0; i < count; i++) {
		__asm__("nop");
	}
}

static void blink_pin(uint32_t port_base, uint8_t pin) {
	volatile uint32_t *data = (volatile uint32_t *)(port_base + GPIO_DATA_OFFSET);
	volatile uint32_t *dir  = (volatile uint32_t *)(port_base + GPIO_DIR_OFFSET);
	volatile uint32_t *den  = (volatile uint32_t *)(port_base + GPIO_DEN_OFFSET);
	
	uint32_t mask = (1 << pin);
	
	// Configura como saída
	*dir |= mask;
	*den |= mask;
	
	// Pisca 3 vezes
	for (int i = 0; i < 3; i++) {
		*data |= mask;
		delay(500000);
		*data &= ~mask;
		delay(500000);
	}
}

int main(void) {
	// Habilita clock para todas as portas GPIO
	SYSCTL_RCGC2_R = 0x7F;  // Bits 0-6: GPIOA-GPIOG
	delay(10000);
	
	while(1) {
		// Testa Port F (mais comum para LEDs)
		blink_pin(GPIOF_BASE, 0);  // PF0
		delay(1000000);
		blink_pin(GPIOF_BASE, 1);  // PF1
		delay(1000000);
		
		// Testa Port E
		blink_pin(GPIOE_BASE, 0);  // PE0
		delay(1000000);
		blink_pin(GPIOE_BASE, 1);  // PE1
		delay(1000000);
		
		// Testa Port G
		blink_pin(GPIOG_BASE, 0);  // PG0
		delay(1000000);
		blink_pin(GPIOG_BASE, 1);  // PG1
		delay(1000000);
		
		// Pausa longa antes de recomeçar
		delay(3000000);
	}
	
	return 0;
}
