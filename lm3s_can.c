/*
 * LM3S8962 Evaluation Board — CAN Bus Loopback Test
 *
 * Demonstra o controlador CAN 2.0 A/B integrado no LM3S8962.
 * Usa o modo LOOPBACK interno (não necessita de outro nó CAN ligado).
 *
 * O que faz:
 *   1. Configura o CAN0 a 500 kbit/s em modo loopback
 *   2. Envia uma mensagem CAN (ID 0x100, 4 bytes) via Message Object 1
 *   3. Recebe a mesma mensagem via Message Object 2 (loopback)
 *   4. Compara dados enviados com recebidos
 *   5. LED pisca rápido se OK, lento se erro
 *
 * Para usar com barramento CAN real:
 *   - Comentar a linha CAN_TEST_LBACK (desactivar loopback)
 *   - Ligar um segundo nó CAN ao conector J4 da placa (CAN_H, CAN_L, GND)
 *   - O transceiver on-board (SN65HVD232) já faz a conversão de sinais
 *
 * Hardware (conforme EK-LM3S8962 User's Guide):
 *   PD0 — CAN0RX (via transceiver on-board, conector J4)
 *   PD1 — CAN0TX (via transceiver on-board, conector J4)
 *   PF0 — User LED (indicador de resultado)
 *
 * O libopencm3 NÃO tem driver CAN para LM3S, por isso usamos acesso
 * directo aos registos (como documentado no datasheet, capítulo 17).
 *
 * Referências:
 *   - LM3S8962 Datasheet, capítulo 17 (Controller Area Network)
 *   - Bosch C_CAN User's Manual (o CAN controller é baseado neste IP)
 *   - EK-LM3S8962 Evaluation Board User's Guide
 */

#include <libopencm3/lm3s/rcc.h>
#include <libopencm3/lm3s/gpio.h>
#include <libopencm3/lm3s/systemcontrol.h>

/* ================================================================== */
/*  Registos CAN0 (base 0x40040000)                                   */
/*  Ref: LM3S8962 Datasheet, Table 17-1                               */
/* ================================================================== */

#define CAN0_BASE       0x40040000

/* Registos de controlo */
#define CAN_CTL         MMIO32(CAN0_BASE + 0x000)  /* Control           */
#define CAN_STS         MMIO32(CAN0_BASE + 0x004)  /* Status            */
#define CAN_ERR         MMIO32(CAN0_BASE + 0x008)  /* Error Counter     */
#define CAN_BIT         MMIO32(CAN0_BASE + 0x00C)  /* Bit Timing        */
#define CAN_INT         MMIO32(CAN0_BASE + 0x010)  /* Interrupt         */
#define CAN_TST         MMIO32(CAN0_BASE + 0x014)  /* Test              */
#define CAN_BRPE        MMIO32(CAN0_BASE + 0x018)  /* Baud Rate Presc.  */

/* Interface 1 (para TX / configuração) */
#define CAN_IF1CRQ      MMIO32(CAN0_BASE + 0x020)  /* IF1 Cmd Request   */
#define CAN_IF1CMSK     MMIO32(CAN0_BASE + 0x024)  /* IF1 Cmd Mask      */
#define CAN_IF1MSK1     MMIO32(CAN0_BASE + 0x028)  /* IF1 Mask 1        */
#define CAN_IF1MSK2     MMIO32(CAN0_BASE + 0x02C)  /* IF1 Mask 2        */
#define CAN_IF1ARB1     MMIO32(CAN0_BASE + 0x030)  /* IF1 Arbitration 1 */
#define CAN_IF1ARB2     MMIO32(CAN0_BASE + 0x034)  /* IF1 Arbitration 2 */
#define CAN_IF1MCTL     MMIO32(CAN0_BASE + 0x038)  /* IF1 Msg Control   */
#define CAN_IF1DA1      MMIO32(CAN0_BASE + 0x03C)  /* IF1 Data A1       */
#define CAN_IF1DA2      MMIO32(CAN0_BASE + 0x040)  /* IF1 Data A2       */
#define CAN_IF1DB1      MMIO32(CAN0_BASE + 0x044)  /* IF1 Data B1       */
#define CAN_IF1DB2      MMIO32(CAN0_BASE + 0x048)  /* IF1 Data B2       */

/* Interface 2 (para RX) */
#define CAN_IF2CRQ      MMIO32(CAN0_BASE + 0x080)  /* IF2 Cmd Request   */
#define CAN_IF2CMSK     MMIO32(CAN0_BASE + 0x084)  /* IF2 Cmd Mask      */
#define CAN_IF2MSK1     MMIO32(CAN0_BASE + 0x088)  /* IF2 Mask 1        */
#define CAN_IF2MSK2     MMIO32(CAN0_BASE + 0x08C)  /* IF2 Mask 2        */
#define CAN_IF2ARB1     MMIO32(CAN0_BASE + 0x090)  /* IF2 Arbitration 1 */
#define CAN_IF2ARB2     MMIO32(CAN0_BASE + 0x094)  /* IF2 Arbitration 2 */
#define CAN_IF2MCTL     MMIO32(CAN0_BASE + 0x098)  /* IF2 Msg Control   */
#define CAN_IF2DA1      MMIO32(CAN0_BASE + 0x09C)  /* IF2 Data A1       */
#define CAN_IF2DA2      MMIO32(CAN0_BASE + 0x0A0)  /* IF2 Data A2       */
#define CAN_IF2DB1      MMIO32(CAN0_BASE + 0x0A4)  /* IF2 Data B1       */
#define CAN_IF2DB2      MMIO32(CAN0_BASE + 0x0A8)  /* IF2 Data B2       */

/* Status de mensagens */
#define CAN_NWDA1       MMIO32(CAN0_BASE + 0x120)  /* New Data 1        */
#define CAN_MSG1VAL     MMIO32(CAN0_BASE + 0x160)  /* Msg Valid 1       */

/* ================================================================== */
/*  Bits dos registos CAN                                              */
/* ================================================================== */

/* CAN_CTL bits */
#define CTL_INIT        (1 << 0)  /* Initialization mode               */
#define CTL_IE          (1 << 1)  /* Interrupt Enable                  */
#define CTL_SIE         (1 << 2)  /* Status Interrupt Enable           */
#define CTL_EIE         (1 << 3)  /* Error Interrupt Enable            */
#define CTL_DAR         (1 << 5)  /* Disable Automatic Retransmission  */
#define CTL_CCE         (1 << 6)  /* Configuration Change Enable       */
#define CTL_TEST        (1 << 7)  /* Test mode enable                  */

/* CAN_STS bits */
#define STS_LEC_MASK    (0x07 << 0)  /* Last Error Code              */
#define STS_TXOK        (1 << 3)     /* TX Success                   */
#define STS_RXOK        (1 << 4)     /* RX Success                   */
#define STS_EPASS       (1 << 5)     /* Error Passive                */
#define STS_EWARN       (1 << 6)     /* Warning Status               */
#define STS_BOFF        (1 << 7)     /* Bus Off                      */

/* CAN_TST bits */
#define TST_BASIC       (1 << 2)  /* Basic mode                       */
#define TST_SILENT      (1 << 3)  /* Silent mode                      */
#define TST_LBACK       (1 << 4)  /* Loopback mode                    */

/* CAN_IFxCMSK bits */
#define CMSK_DATAB      (1 << 0)  /* Access Data Bytes 4-7            */
#define CMSK_DATAA      (1 << 1)  /* Access Data Bytes 0-3            */
#define CMSK_TXRQST     (1 << 2)  /* Access TX Request (read=NewDat)  */
#define CMSK_CLRINTPND  (1 << 3)  /* Clear Interrupt Pending          */
#define CMSK_CONTROL    (1 << 4)  /* Access Control bits              */
#define CMSK_ARB        (1 << 5)  /* Access Arbitration bits          */
#define CMSK_MASK       (1 << 6)  /* Access Mask bits                 */
#define CMSK_WRNRD      (1 << 7)  /* Write (1) / Read (0) direction   */

/* CAN_IFxARB2 bits (11-bit standard ID) */
#define ARB2_DIR        (1 << 13) /* Direction: 1=TX, 0=RX            */
#define ARB2_XTD        (1 << 14) /* Extended ID (29-bit)             */
#define ARB2_MSGVAL     (1 << 15) /* Message Valid                    */

/* CAN_IFxMCTL bits */
#define MCTL_DLC(n)     ((n) & 0x0F) /* Data Length Code (0-8)        */
#define MCTL_EOB        (1 << 7)     /* End of Buffer                 */
#define MCTL_TXRQST     (1 << 8)     /* TX Request                    */
#define MCTL_RMTEN      (1 << 9)     /* Remote Enable                 */
#define MCTL_RXIE       (1 << 10)    /* RX Interrupt Enable           */
#define MCTL_TXIE       (1 << 11)    /* TX Interrupt Enable           */
#define MCTL_UMASK      (1 << 12)    /* Use Acceptance Mask           */
#define MCTL_INTPND     (1 << 13)    /* Interrupt Pending             */
#define MCTL_MSGLST     (1 << 14)    /* Message Lost                  */
#define MCTL_NEWDAT     (1 << 15)    /* New Data                      */

/* ================================================================== */
/*  Definições de hardware                                             */
/* ================================================================== */

#define LED_PORT     GPIOF
#define LED_PIN      GPIO0   /* PF0 */

#define CAN_PORT     GPIOD
#define CAN_RX_PIN   GPIO0   /* PD0 = CAN0RX */
#define CAN_TX_PIN   GPIO1   /* PD1 = CAN0TX */

/* Bits de clock */
#define RCGC2_PORTD  (1 << 3)
#define RCGC2_PORTF  (1 << 5)
#define RCGC0_CAN0   (1 << 24)

/* Mensagem de teste */
#define CAN_MSG_ID    0x100  /* ID 11-bit: 0x100 (256 decimal)       */
#define CAN_MSG_LEN   4     /* 4 bytes de dados                      */
#define CAN_TX_MSGOBJ 1     /* Message Object 1 para TX              */
#define CAN_RX_MSGOBJ 2     /* Message Object 2 para RX              */

/* ================================================================== */
/*  Delay por software                                                 */
/* ================================================================== */

static void delay_ms(uint32_t ms) {
	for (uint32_t i = 0; i < ms; i++) {
		for (volatile uint32_t j = 0; j < 16667; j++) {
			__asm__("nop");
		}
	}
}

/* ================================================================== */
/*  Espera que a interface CAN IF esteja livre                         */
/* ================================================================== */

/*
 * Após escrever um número de Message Object em IFxCRQ, o hardware
 * transfere dados entre os registos IF e a Message RAM.
 * O bit 15 (BUSY) indica que a transferência está em curso.
 */
static void can_wait_if1(void) {
	while (CAN_IF1CRQ & (1 << 15));
}

static void can_wait_if2(void) {
	while (CAN_IF2CRQ & (1 << 15));
}

/* ================================================================== */
/*  Configuração do sistema                                            */
/* ================================================================== */

static void clock_setup(void) {
	rcc_clock_setup_in_xtal_8mhz_out_50mhz();
}

static void gpio_setup(void) {
	/* Habilitar clocks: Port D (CAN), Port F (LED) */
	SYSTEMCONTROL_RCGC2 |= RCGC2_PORTD | RCGC2_PORTF;
	for (volatile int i = 0; i < 16; i++);

	/* LED (PF0): saída digital */
	GPIO_DIR(LED_PORT) |= LED_PIN;
	GPIO_DEN(LED_PORT) |= LED_PIN;
	gpio_clear(LED_PORT, LED_PIN);

	/*
	 * CAN pins (PD0=RX, PD1=TX): função alternativa
	 * O AFSEL activa a função CAN nestes pinos.
	 * O transceiver SN65HVD232 na placa converte para sinais diferenciais.
	 */
	GPIO_AFSEL(CAN_PORT) |= (CAN_RX_PIN | CAN_TX_PIN);
	GPIO_DEN(CAN_PORT)   |= (CAN_RX_PIN | CAN_TX_PIN);
	GPIO_DR8R(CAN_PORT)  |= CAN_TX_PIN;  /* 8 mA drive no TX */
}

/* ================================================================== */
/*  Configuração do CAN0                                               */
/* ================================================================== */

static void can_setup(void) {
	/* 1. Habilitar clock do CAN0 (bit 24 do RCGC0) */
	SYSTEMCONTROL_RCGC0 |= RCGC0_CAN0;
	for (volatile int i = 0; i < 16; i++);

	/* 2. Entrar em modo Init (necessário para configurar bit timing) */
	CAN_CTL = CTL_INIT;

	/* 3. Habilitar alteração de configuração */
	CAN_CTL |= CTL_CCE;

	/*
	 * 4. Configurar bit timing para 500 kbit/s
	 *
	 * O clock de sistema é 50 MHz.
	 * Bit rate = fSYS / (prescaler × (1 + TSEG1 + TSEG2))
	 *
	 * Escolhemos:
	 *   Prescaler (BRP) = 5  → registo = 4 (BRP-1)
	 *   TSEG1 = 12  → registo = 11 (TSEG1-1), bits [11:8]
	 *   TSEG2 = 7   → registo = 6  (TSEG2-1), bits [14:12]
	 *   SJW   = 4   → registo = 3  (SJW-1),   bits [7:6]
	 *
	 *   Bit rate = 50 000 000 / (5 × (1 + 12 + 7))
	 *            = 50 000 000 / (5 × 20)
	 *            = 50 000 000 / 100
	 *            = 500 000 = 500 kbit/s ✓
	 *
	 *   Sample point = (1 + TSEG1) / (1 + TSEG1 + TSEG2)
	 *                = 13 / 20 = 65%
	 */
	CAN_BIT = (6 << 12)    /* TSEG2 = 7 (valor-1 = 6) */
	        | (11 << 8)    /* TSEG1 = 12 (valor-1 = 11) */
	        | (3 << 6)     /* SJW   = 4 (valor-1 = 3) */
	        | (4 << 0);    /* BRP   = 5 (valor-1 = 4) */

	CAN_BRPE = 0;  /* Sem extensão de prescaler */

	/*
	 * 5. Activar modo TEST + LOOPBACK
	 *
	 * No modo loopback, o TX é ligado internamente ao RX.
	 * Não é necessário ter outro nó CAN.
	 * Para usar com barramento real, comentar estas 2 linhas:
	 */
	CAN_CTL |= CTL_TEST;
	CAN_TST = TST_LBACK;

	/*
	 * 6. Invalidar todos os 32 Message Objects
	 *
	 * Antes de usar, cada Message Object deve ser marcado como inválido.
	 * Usamos IF1 para escrever ARB2.MSGVAL=0 em cada um.
	 */
	can_wait_if1();
	CAN_IF1CMSK = CMSK_WRNRD | CMSK_ARB;  /* Escrita, aceder arb */
	CAN_IF1ARB1 = 0;
	CAN_IF1ARB2 = 0;  /* MSGVAL = 0 → inválido */
	for (int i = 1; i <= 32; i++) {
		CAN_IF1CRQ = i;  /* Aplicar ao Message Object i */
		can_wait_if1();
	}

	/* 7. Sair do modo Init → CAN fica operacional */
	CAN_CTL &= ~(CTL_INIT | CTL_CCE);
}

/* ================================================================== */
/*  Configurar Message Object para RX                                  */
/* ================================================================== */

/*
 * Configura o Message Object 2 para receber mensagens com ID 0x100.
 *
 * O filtro de aceitação usa a máscara: só aceita mensagens onde
 * o ID corresponde exactamente ao configurado.
 */
static void can_setup_rx(void) {
	can_wait_if1();

	/* Escrever: mask + arb + control */
	CAN_IF1CMSK = CMSK_WRNRD | CMSK_MASK | CMSK_ARB | CMSK_CONTROL;

	/* Máscara: todos os bits do ID devem corresponder (filtro exacto) */
	CAN_IF1MSK1 = 0;
	CAN_IF1MSK2 = (0x7FF << 2);  /* 11-bit mask = all bits */

	/*
	 * Arbitração: ID = 0x100, direcção = RX (DIR=0), mensagem válida
	 * Para ID 11-bit standard: bits [12:2] do ARB2 = ID
	 */
	CAN_IF1ARB1 = 0;
	CAN_IF1ARB2 = ARB2_MSGVAL | ((CAN_MSG_ID & 0x7FF) << 2);
	/* DIR=0 (RX) implícito pois não definimos ARB2_DIR */

	/* Controlo: DLC=4, usar máscara, EOB */
	CAN_IF1MCTL = MCTL_DLC(CAN_MSG_LEN) | MCTL_UMASK | MCTL_EOB;

	/* Aplicar ao Message Object 2 */
	CAN_IF1CRQ = CAN_RX_MSGOBJ;
	can_wait_if1();
}

/* ================================================================== */
/*  Enviar uma mensagem CAN                                            */
/* ================================================================== */

/*
 * Envia uma mensagem CAN standard (11-bit) com os dados fornecidos.
 * Usa o Message Object 1 (TX).
 *
 * data[0..3] são empacotados em DataA1 e DataA2 (little-endian).
 */
static void can_send(uint16_t id, const uint8_t *data, uint8_t len) {
	can_wait_if1();

	/* Escrever: arb + control + dados A + dados B + TX request */
	CAN_IF1CMSK = CMSK_WRNRD | CMSK_ARB | CMSK_CONTROL
	            | CMSK_DATAA | CMSK_DATAB | CMSK_TXRQST;

	/* Arbitração: ID, direcção TX, mensagem válida */
	CAN_IF1ARB1 = 0;
	CAN_IF1ARB2 = ARB2_MSGVAL | ARB2_DIR | ((id & 0x7FF) << 2);

	/* Controlo: DLC, EOB, TX request */
	CAN_IF1MCTL = MCTL_DLC(len) | MCTL_EOB | MCTL_TXRQST;

	/*
	 * Dados (little-endian, 2 bytes por registo):
	 *   DA1 = data[0] | (data[1] << 8)
	 *   DA2 = data[2] | (data[3] << 8)
	 *   DB1 = data[4] | (data[5] << 8)
	 *   DB2 = data[6] | (data[7] << 8)
	 */
	CAN_IF1DA1 = (len > 0 ? data[0] : 0) | (len > 1 ? (data[1] << 8) : 0);
	CAN_IF1DA2 = (len > 2 ? data[2] : 0) | (len > 3 ? (data[3] << 8) : 0);
	CAN_IF1DB1 = (len > 4 ? data[4] : 0) | (len > 5 ? (data[5] << 8) : 0);
	CAN_IF1DB2 = (len > 6 ? data[6] : 0) | (len > 7 ? (data[7] << 8) : 0);

	/* Iniciar transmissão: escrever número do Message Object */
	CAN_IF1CRQ = CAN_TX_MSGOBJ;
	can_wait_if1();
}

/* ================================================================== */
/*  Receber uma mensagem CAN                                           */
/* ================================================================== */

/*
 * Tenta ler dados do Message Object 2 (RX).
 * Retorna 1 se havia dados novos, 0 caso contrário.
 * Os dados são escritos em rx_data[] (até 8 bytes).
 */
static int can_receive(uint8_t *rx_data, uint8_t *rx_len) {
	can_wait_if2();

	/*
	 * Ler do Message Object 2: control + dados, limpar interrupt pending
	 * WRNRD = 0 → leitura
	 */
	CAN_IF2CMSK = CMSK_CONTROL | CMSK_DATAA | CMSK_DATAB | CMSK_CLRINTPND;
	CAN_IF2CRQ = CAN_RX_MSGOBJ;
	can_wait_if2();

	/* Verificar se há dados novos (NEWDAT bit 15 do MCTL) */
	uint32_t mctl = CAN_IF2MCTL;
	if (!(mctl & MCTL_NEWDAT)) {
		return 0;  /* Sem dados novos */
	}

	/* Extrair DLC (Data Length Code) */
	*rx_len = mctl & 0x0F;

	/* Extrair dados dos registos (little-endian) */
	uint32_t da1 = CAN_IF2DA1;
	uint32_t da2 = CAN_IF2DA2;
	uint32_t db1 = CAN_IF2DB1;
	uint32_t db2 = CAN_IF2DB2;

	if (*rx_len > 0) rx_data[0] = da1 & 0xFF;
	if (*rx_len > 1) rx_data[1] = (da1 >> 8) & 0xFF;
	if (*rx_len > 2) rx_data[2] = da2 & 0xFF;
	if (*rx_len > 3) rx_data[3] = (da2 >> 8) & 0xFF;
	if (*rx_len > 4) rx_data[4] = db1 & 0xFF;
	if (*rx_len > 5) rx_data[5] = (db1 >> 8) & 0xFF;
	if (*rx_len > 6) rx_data[6] = db2 & 0xFF;
	if (*rx_len > 7) rx_data[7] = (db2 >> 8) & 0xFF;

	return 1;  /* Dados recebidos com sucesso */
}

/* ================================================================== */
/*  Programa principal                                                 */
/* ================================================================== */

int main(void) {
	clock_setup();
	gpio_setup();
	can_setup();
	can_setup_rx();

	/* Dados de teste para enviar */
	uint8_t tx_data[CAN_MSG_LEN] = { 0xDE, 0xAD, 0xBE, 0xEF };
	uint8_t rx_data[8] = { 0 };
	uint8_t rx_len = 0;
	uint32_t tx_count = 0;

	while (1) {
		/* Incrementar contador no byte 0 a cada envio */
		tx_data[0] = (uint8_t)(tx_count & 0xFF);

		/* Enviar mensagem CAN */
		can_send(CAN_MSG_ID, tx_data, CAN_MSG_LEN);

		/* Esperar um pouco para a mensagem circular (loopback) */
		delay_ms(10);

		/* Tentar receber */
		if (can_receive(rx_data, &rx_len)) {
			/*
			 * Verificar se os dados recebidos correspondem aos enviados.
			 * Em modo loopback, devem ser idênticos.
			 */
			int match = (rx_len == CAN_MSG_LEN);
			for (int i = 0; i < CAN_MSG_LEN && match; i++) {
				if (rx_data[i] != tx_data[i]) match = 0;
			}

			if (match) {
				/* Sucesso: LED pisca rápido (indica comunicação OK) */
				gpio_set(LED_PORT, LED_PIN);
				delay_ms(50);
				gpio_clear(LED_PORT, LED_PIN);
				delay_ms(50);
			} else {
				/* Erro: dados não correspondem → LED pisca lento */
				gpio_set(LED_PORT, LED_PIN);
				delay_ms(500);
				gpio_clear(LED_PORT, LED_PIN);
				delay_ms(500);
			}
		} else {
			/* Sem resposta: LED apagado 1 segundo */
			gpio_clear(LED_PORT, LED_PIN);
			delay_ms(1000);
		}

		tx_count++;
		delay_ms(200);
	}

	return 0;
}
