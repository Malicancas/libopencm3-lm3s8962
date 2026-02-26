// LM3S8962 Evaluation Board - OLED Display Control
// Display: RIT OLED-96x16 (SSD1303 controller)
// Comunicação: SSI0 (SPI)
// Resolução: 96x16 pixels (2 páginas de 8 pixels cada)

#include <libopencm3/cm3/common.h>
#include <libopencm3/lm3s/memorymap.h>

// ===== System Control =====
#define SYSCTL_RCGC1_R      (*((volatile uint32_t *)0x400FE104))
#define SYSCTL_RCGC2_R      (*((volatile uint32_t *)0x400FE108))

// ===== GPIO Port A (SSI0) =====
#define GPIO_PORTA_BASE     0x40004000
#define GPIO_PORTA_DIR_R    (*((volatile uint32_t *)(GPIO_PORTA_BASE + 0x400)))
#define GPIO_PORTA_AFSEL_R  (*((volatile uint32_t *)(GPIO_PORTA_BASE + 0x420)))
#define GPIO_PORTA_DEN_R    (*((volatile uint32_t *)(GPIO_PORTA_BASE + 0x51C)))
#define GPIO_PORTA_DATA_R   (*((volatile uint32_t *)(GPIO_PORTA_BASE + 0x3FC)))
#define GPIO_PORTA_DR2R_R   (*((volatile uint32_t *)(GPIO_PORTA_BASE + 0x500)))

// ===== GPIO Port H (OLED Control) =====
#define GPIO_PORTH_BASE     0x40026000
#define GPIO_PORTH_DATA_R   (*((volatile uint32_t *)(GPIO_PORTH_BASE + 0x3FC)))
#define GPIO_PORTH_DIR_R    (*((volatile uint32_t *)(GPIO_PORTH_BASE + 0x400)))
#define GPIO_PORTH_DEN_R    (*((volatile uint32_t *)(GPIO_PORTH_BASE + 0x51C)))
#define GPIO_PORTH_DR2R_R   (*((volatile uint32_t *)(GPIO_PORTH_BASE + 0x500)))

// ===== SSI0 (SPI) Registers =====
#define SSI0_BASE           0x40008000
#define SSI0_CR0_R          (*((volatile uint32_t *)(SSI0_BASE + 0x000)))
#define SSI0_CR1_R          (*((volatile uint32_t *)(SSI0_BASE + 0x004)))
#define SSI0_DR_R           (*((volatile uint32_t *)(SSI0_BASE + 0x008)))
#define SSI0_SR_R           (*((volatile uint32_t *)(SSI0_BASE + 0x00C)))
#define SSI0_CPSR_R         (*((volatile uint32_t *)(SSI0_BASE + 0x010)))
#define SSI0_CC_R           (*((volatile uint32_t *)(SSI0_BASE + 0xFC8)))

// OLED Control Pins (Port H)
#define OLED_DC_PIN     (1 << 2)  // PH2 - Data/Command
#define OLED_EN_PIN     (1 << 3)  // PH3 - Enable (Power)

// SSI Pins (Port A)
#define SSI_CLK         (1 << 2)  // PA2 - SSI0CLK
#define SSI_FSS         (1 << 3)  // PA3 - SSI0FSS (CS)
#define SSI_TX          (1 << 5)  // PA5 - SSI0TX

// SSD1303 Commands
#define CMD_DISPLAY_OFF         0xAE
#define CMD_DISPLAY_ON          0xAF
#define CMD_SET_CONTRAST        0x81
#define CMD_SET_REMAP           0xA0
#define CMD_ENTIRE_DISPLAY_ON   0xA4
#define CMD_NORMAL_DISPLAY      0xA6
#define CMD_INVERSE_DISPLAY     0xA7
#define CMD_SET_MULTIPLEX       0xA8
#define CMD_SET_DC_DC           0xAD
#define CMD_SET_DISPLAY_OFFSET  0xD3
#define CMD_SET_CLOCK_DIV       0xD5
#define CMD_SET_PRECHARGE       0xD9
#define CMD_SET_COM_PINS        0xDA
#define CMD_SET_VCOM_DETECT     0xDB
#define CMD_SET_PAGE_ADDR       0xB0
#define CMD_SET_COL_ADDR_LOW    0x00
#define CMD_SET_COL_ADDR_HIGH   0x10
#define CMD_SET_START_LINE      0x40

// Display buffer (96 pixels wide x 2 pages of 8 pixels = 192 bytes)
static uint8_t oled_buffer[2][96];

// ===== Delay Function =====
static void delay_ms(uint32_t ms) {
    // Assuming ~8MHz internal oscillator (default)
    for (volatile uint32_t i = 0; i < ms * 2000; i++) {
        __asm__("nop");
    }
}

static void delay_us(uint32_t us) {
    for (volatile uint32_t i = 0; i < us * 2; i++) {
        __asm__("nop");
    }
}

// ===== SSI0 (SPI) Functions =====
static void ssi0_init(void) {
    // Enable SSI0 clock (bit 4)
    SYSCTL_RCGC1_R |= (1 << 4);
    
    // Enable GPIO Port A clock (bit 0)
    SYSCTL_RCGC2_R |= (1 << 0);
    
    delay_ms(10);
    
    // Configure PA2 (CLK), PA3 (FSS), PA5 (TX) for SSI
    GPIO_PORTA_DIR_R |= (SSI_CLK | SSI_TX);  // CLK and TX as outputs
    GPIO_PORTA_DIR_R &= ~SSI_FSS;  // FSS as input (not used in this mode)
    GPIO_PORTA_AFSEL_R |= (SSI_CLK | SSI_FSS | SSI_TX);
    GPIO_PORTA_DEN_R |= (SSI_CLK | SSI_FSS | SSI_TX);
    GPIO_PORTA_DR2R_R |= (SSI_CLK | SSI_TX);  // 2mA drive strength
    
    // Disable SSI before configuration
    SSI0_CR1_R = 0x00;
    
    // Configure SSI: Master mode, SPO=0, SPH=0, 8-bit data
    // Freescale SPI format (mode 0: CPOL=0, CPHA=0)
    SSI0_CR0_R = 0x0007;  // SCR=0, SPH=0, SPO=0, FRF=0 (Freescale), DSS=7 (8-bit)
    
    // Set clock prescaler (divide by 4 for ~2 MHz from 8MHz clock)
    SSI0_CPSR_R = 4;
    
    // Use system clock
    SSI0_CC_R = 0;
    
    // Enable SSI
    SSI0_CR1_R = 0x02;  // SSE=1, MS=0 (master)
}

static void ssi0_write(uint8_t data) {
    // Wait until transmit FIFO not full (bit 1 = TNF)
    while (!(SSI0_SR_R & 0x02));
    
    // Write data
    SSI0_DR_R = data;
    
    // Wait until not busy (bit 4 = BSY)
    while (SSI0_SR_R & 0x10);
    
    // Small delay for OLED processing
    delay_us(1);
}

// ===== OLED Control Functions =====
static void oled_write_command(uint8_t cmd) {
    // Set DC low for command
    GPIO_PORTH_DATA_R &= ~OLED_DC_PIN;
    delay_us(1);
    
    // Send command via SSI
    ssi0_write(cmd);
    
    delay_us(5);
}

static void oled_write_data(uint8_t data) {
    // Set DC high for data
    GPIO_PORTH_DATA_R |= OLED_DC_PIN;
    delay_us(1);
    
    // Send data via SSI
    ssi0_write(data);
}

void oled_init(void) {
    // Initialize SSI0 first
    ssi0_init();
    
    // Enable GPIO Port H clock (bit 7)
    SYSCTL_RCGC2_R |= (1 << 7);
    
    delay_ms(10);
    
    // Configure PH2 (DC) and PH3 (EN) as outputs
    GPIO_PORTH_DIR_R |= (OLED_DC_PIN | OLED_EN_PIN);
    GPIO_PORTH_DEN_R |= (OLED_DC_PIN | OLED_EN_PIN);
    GPIO_PORTH_DR2R_R |= (OLED_DC_PIN | OLED_EN_PIN);
    
    // Start with EN low and DC low
    GPIO_PORTH_DATA_R &= ~(OLED_DC_PIN | OLED_EN_PIN);
    delay_ms(10);
    
    // Power on OLED (EN high)
    GPIO_PORTH_DATA_R |= OLED_EN_PIN;
    delay_ms(100);
    
    // Initialization sequence for RIT OLED (SSD1303)
    oled_write_command(CMD_DISPLAY_OFF);              // Display off
    
    oled_write_command(CMD_SET_REMAP | 0x01);         // Segment remap A0/A1
    oled_write_command(0xC8);                         // COM scan direction
    
    oled_write_command(CMD_SET_MULTIPLEX);            // Set multiplex ratio
    oled_write_command(0x0F);                         // 1/16 duty (16 rows)
    
    oled_write_command(CMD_SET_DISPLAY_OFFSET);       // Set display offset
    oled_write_command(0x00);                         // No offset
    
    oled_write_command(CMD_SET_START_LINE | 0x00);    // Set start line address
    
    oled_write_command(CMD_SET_DC_DC);                // DC-DC control
    oled_write_command(0x8B);                         // Enable DC-DC converter at 7.5V
    
    oled_write_command(CMD_SET_CONTRAST);             // Set contrast control
    oled_write_command(0xFF);                         // Maximum contrast
    
    oled_write_command(CMD_SET_PRECHARGE);            // Set pre-charge period
    oled_write_command(0xF1);                         // Pre-charge period 0xF1
    
    oled_write_command(CMD_SET_VCOM_DETECT);          // Set VCOM deselect level
    oled_write_command(0x40);                         // VCOM deselect level
    
    oled_write_command(CMD_SET_CLOCK_DIV);            // Set oscillator frequency
    oled_write_command(0x80);                         // Default clock divide ratio
    
    oled_write_command(CMD_NORMAL_DISPLAY);           // Normal display (not inverted)
    oled_write_command(CMD_ENTIRE_DISPLAY_ON);        // Display follows RAM content
    
    // Clear display
    for (int page = 0; page < 2; page++) {
        oled_write_command(CMD_SET_PAGE_ADDR | page);
        oled_write_command(CMD_SET_COL_ADDR_LOW | 0x00);
        oled_write_command(CMD_SET_COL_ADDR_HIGH | 0x00);
        
        for (int col = 0; col < 96; col++) {
            oled_write_data(0x00);
        }
    }
    
    oled_write_command(CMD_DISPLAY_ON);               // Display on
    
    delay_ms(100);
}

void oled_clear(void) {
    // Clear buffer
    for (int page = 0; page < 2; page++) {
        for (int col = 0; col < 96; col++) {
            oled_buffer[page][col] = 0x00;
        }
    }
}

void oled_update(void) {
    // Update display from buffer
    for (int page = 0; page < 2; page++) {
        // Set page address
        oled_write_command(CMD_SET_PAGE_ADDR | page);
        
        // Set column address (0)
        oled_write_command(CMD_SET_COL_ADDR_LOW | 0x00);
        oled_write_command(CMD_SET_COL_ADDR_HIGH | 0x00);
        
        // Write page data
        for (int col = 0; col < 96; col++) {
            oled_write_data(oled_buffer[page][col]);
        }
    }
}

void oled_set_pixel(int x, int y, int on) {
    if (x < 0 || x >= 96 || y < 0 || y >= 16) return;
    
    int page = y / 8;
    int bit = y % 8;
    
    if (on) {
        oled_buffer[page][x] |= (1 << bit);
    } else {
        oled_buffer[page][x] &= ~(1 << bit);
    }
}

void oled_fill(int on) {
    uint8_t value = on ? 0xFF : 0x00;
    for (int page = 0; page < 2; page++) {
        for (int col = 0; col < 96; col++) {
            oled_buffer[page][col] = value;
        }
    }
}

// Simple 5x7 font (characters 32-127)
static const uint8_t font_5x7[][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, // Space (32)
    {0x00, 0x00, 0x5F, 0x00, 0x00}, // !
    {0x00, 0x07, 0x00, 0x07, 0x00}, // "
    {0x14, 0x7F, 0x14, 0x7F, 0x14}, // #
    {0x24, 0x2A, 0x7F, 0x2A, 0x12}, // $
    {0x23, 0x13, 0x08, 0x64, 0x62}, // %
    {0x36, 0x49, 0x55, 0x22, 0x50}, // &
    {0x00, 0x05, 0x03, 0x00, 0x00}, // '
    {0x00, 0x1C, 0x22, 0x41, 0x00}, // (
    {0x00, 0x41, 0x22, 0x1C, 0x00}, // )
    {0x14, 0x08, 0x3E, 0x08, 0x14}, // *
    {0x08, 0x08, 0x3E, 0x08, 0x08}, // +
    {0x00, 0x50, 0x30, 0x00, 0x00}, // ,
    {0x08, 0x08, 0x08, 0x08, 0x08}, // -
    {0x00, 0x60, 0x60, 0x00, 0x00}, // .
    {0x20, 0x10, 0x08, 0x04, 0x02}, // /
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, // 0
    {0x00, 0x42, 0x7F, 0x40, 0x00}, // 1
    {0x42, 0x61, 0x51, 0x49, 0x46}, // 2
    {0x21, 0x41, 0x45, 0x4B, 0x31}, // 3
    {0x18, 0x14, 0x12, 0x7F, 0x10}, // 4
    {0x27, 0x45, 0x45, 0x45, 0x39}, // 5
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, // 6
    {0x01, 0x71, 0x09, 0x05, 0x03}, // 7
    {0x36, 0x49, 0x49, 0x49, 0x36}, // 8
    {0x06, 0x49, 0x49, 0x29, 0x1E}, // 9
    {0x00, 0x36, 0x36, 0x00, 0x00}, // :
    {0x00, 0x56, 0x36, 0x00, 0x00}, // ;
    {0x08, 0x14, 0x22, 0x41, 0x00}, // <
    {0x14, 0x14, 0x14, 0x14, 0x14}, // =
    {0x00, 0x41, 0x22, 0x14, 0x08}, // >
    {0x02, 0x01, 0x51, 0x09, 0x06}, // ?
    {0x32, 0x49, 0x79, 0x41, 0x3E}, // @
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, // A
    {0x7F, 0x49, 0x49, 0x49, 0x36}, // B
    {0x3E, 0x41, 0x41, 0x41, 0x22}, // C
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, // D
    {0x7F, 0x49, 0x49, 0x49, 0x41}, // E
    {0x7F, 0x09, 0x09, 0x09, 0x01}, // F
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, // G
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, // H
    {0x00, 0x41, 0x7F, 0x41, 0x00}, // I
    {0x20, 0x40, 0x41, 0x3F, 0x01}, // J
    {0x7F, 0x08, 0x14, 0x22, 0x41}, // K
    {0x7F, 0x40, 0x40, 0x40, 0x40}, // L
    {0x7F, 0x02, 0x0C, 0x02, 0x7F}, // M
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, // N
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, // O
    {0x7F, 0x09, 0x09, 0x09, 0x06}, // P
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, // Q
    {0x7F, 0x09, 0x19, 0x29, 0x46}, // R
    {0x46, 0x49, 0x49, 0x49, 0x31}, // S
    {0x01, 0x01, 0x7F, 0x01, 0x01}, // T
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, // U
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, // V
    {0x3F, 0x40, 0x38, 0x40, 0x3F}, // W
    {0x63, 0x14, 0x08, 0x14, 0x63}, // X
    {0x07, 0x08, 0x70, 0x08, 0x07}, // Y
    {0x61, 0x51, 0x49, 0x45, 0x43}, // Z
};

void oled_draw_char(int x, int y, char c) {
    if (c < 32 || c > 90) c = 32; // Limit to available characters
    
    const uint8_t *char_data = font_5x7[c - 32];
    
    for (int col = 0; col < 5; col++) {
        if (x + col >= 96) break;
        
        for (int bit = 0; bit < 8; bit++) {
            if (y + bit >= 16) break;
            
            if (char_data[col] & (1 << bit)) {
                oled_set_pixel(x + col, y + bit, 1);
            }
        }
    }
}

void oled_draw_string(int x, int y, const char *str) {
    int pos_x = x;
    
    while (*str) {
        if (pos_x >= 96) break;
        
        oled_draw_char(pos_x, y, *str);
        pos_x += 6; // 5 pixels + 1 spacing
        str++;
    }
}

void oled_draw_line(int x0, int y0, int x1, int y1) {
    int dx = x1 - x0;
    int dy = y1 - y0;
    
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;
    
    while (1) {
        oled_set_pixel(x0, y0, 1);
        
        if (x0 == x1 && y0 == y1) break;
        
        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void oled_draw_rect(int x, int y, int w, int h, int filled) {
    if (filled) {
        for (int i = 0; i < h; i++) {
            for (int j = 0; j < w; j++) {
                oled_set_pixel(x + j, y + i, 1);
            }
        }
    } else {
        oled_draw_line(x, y, x + w - 1, y);
        oled_draw_line(x + w - 1, y, x + w - 1, y + h - 1);
        oled_draw_line(x + w - 1, y + h - 1, x, y + h - 1);
        oled_draw_line(x, y + h - 1, x, y);
    }
}

// ===== Exemplo de Uso =====
int main(void) {
    // Inicializa OLED
    oled_init();
    
    // Limpa buffer
    oled_clear();
    
    // Desenha texto
    oled_draw_string(5, 1, "LM3S8962");
    oled_draw_string(10, 9, "OLED OK");
    
    // Desenha retângulo
    oled_draw_rect(0, 0, 96, 16, 0);
    
    // Atualiza display
    oled_update();
    
    delay_ms(2000);
    
    // Loop principal - animação simples
    int offset = 0;
    while (1) {
        oled_clear();
        
        // Texto animado
        oled_draw_string(offset, 4, ">>> DEMO <<<");
        
        // Barra inferior
        for (int i = 0; i < 96; i++) {
            if ((i + offset) % 4 < 2) {
                oled_set_pixel(i, 15, 1);
            }
        }
        
        oled_update();
        
        offset = (offset + 1) % 96;
        delay_ms(50);
    }
    
    return 0;
}
