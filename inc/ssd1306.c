#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "math.h"
#include "pico/stdlib.h"
#include "pico/binary_info.h"
#include "hardware/i2c.h"

// BitDogLab GPIO configuration (seguindo o padrão oficial)
const uint I2C_SDA = 14;  // GPIO 14 - SDA
const uint I2C_SCL = 15;  // GPIO 15 - SCL

// Buffer length global variable
uint16_t ssd1306_buffer_length = 0;

// Static variables for compatibility
static uint8_t SSD1306_Buffer[1024]; // 128x64/8 = 1024 bytes
static SSD1306_t SSD1306_State;

// BitDogLab I2C communication functions
static void ssd1306_write_cmd(uint8_t cmd) {
    uint8_t buffer[2] = {0x80, cmd}; // Co=1, D/C=0
    i2c_write_blocking(i2c1, 0x3C, buffer, 2, false);
}

static void ssd1306_write_data_block(uint8_t *data, size_t len) {
    uint8_t buffer[len + 1];
    buffer[0] = 0x40; // Co=0, D/C=1
    memcpy(&buffer[1], data, len);
    i2c_write_blocking(i2c1, 0x3C, buffer, len + 1, false);
}

// BitDogLab: Inicialização do SSD1306 (seguindo padrão oficial)
void ssd1306_init(void) {
    printf("=== INICIALIZANDO SSD1306 - PADRÃO BITDOGLAB OFICIAL ===\n");
    printf("GPIO: SDA=%d, SCL=%d\n", I2C_SDA, I2C_SCL);
    printf("I2C: Port=i2c1, Addr=0x3C, Clock=%dkHz\n", ssd1306_i2c_clock);
    
    sleep_ms(100);  // Aguardar estabilização
    
    // Inicialização do I2C seguindo exatamente o padrão BitDogLab
    i2c_init(i2c1, ssd1306_i2c_clock * 1000);
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);
    
    printf("I2C1 inicializado seguindo padrão BitDogLab oficial!\n");
    
    // Teste de comunicação I2C
    uint8_t test_data = 0xAE;  // Display OFF command
    int result = i2c_write_timeout_us(i2c1, 0x3C, &test_data, 1, false, 10000);
    
    if (result == PICO_ERROR_GENERIC || result == PICO_ERROR_TIMEOUT) {
        printf("ERRO: SSD1306 não encontrado no endereço 0x3C\n");
        printf("Verificar conexões físicas:\n");
        printf("- VCC → 3.3V (pino 36) - RECOMENDADO\n");
        printf("- GND → GND\n");
        printf("- SDA → GPIO 14\n");
        printf("- SCL → GPIO 15\n");
        return;
    }
    
    printf("✓ SSD1306 detectado no endereço 0x3C!\n");
    
    // Sequência de inicialização BitDogLab
    printf("Iniciando processo de inicialização BitDogLab...\n");
    
    ssd1306_write_cmd(0xAE); // Display OFF
    ssd1306_write_cmd(0x20); // Set Memory Addressing Mode
    ssd1306_write_cmd(0x00); // Horizontal Addressing Mode
    ssd1306_write_cmd(0xB0); // Set Page Start Address
    ssd1306_write_cmd(0xC8); // Set COM Output Scan Direction
    ssd1306_write_cmd(0x00); // Set low column address
    ssd1306_write_cmd(0x10); // Set high column address
    ssd1306_write_cmd(0x40); // Set start line address
    ssd1306_write_cmd(0x81); // Set contrast control register
    ssd1306_write_cmd(0xFF); // Contraste máximo
    ssd1306_write_cmd(0xA1); // Set Segment Re-map
    ssd1306_write_cmd(0xA6); // Set display mode normal
    ssd1306_write_cmd(0xA8); // Set multiplex ratio
    ssd1306_write_cmd(0x3F); // 1/64 duty
    ssd1306_write_cmd(0xA4); // Output follows RAM content
    ssd1306_write_cmd(0xD3); // Set display offset
    ssd1306_write_cmd(0x00); // Not offset
    ssd1306_write_cmd(0xD5); // Set display clock divide ratio
    ssd1306_write_cmd(0x80); // Set divide ratio
    ssd1306_write_cmd(0xD9); // Set pre-charge period
    ssd1306_write_cmd(0x22); 
    ssd1306_write_cmd(0xDA); // Set com pins hardware configuration
    ssd1306_write_cmd(0x12);
    ssd1306_write_cmd(0xDB); // Set vcomh
    ssd1306_write_cmd(0x20); // 0.77xVcc
    ssd1306_write_cmd(0x8D); // Set DC-DC enable
    ssd1306_write_cmd(0x14); // Enable charge pump
    
    sleep_ms(100);
    
    ssd1306_write_cmd(0xAF); // Display ON
    
    printf("SSD1306 inicializado com sucesso - padrão BitDogLab!\n");
    
    // Inicializar estado
    SSD1306_State.CurrentX = 0;
    SSD1306_State.CurrentY = 0;
    SSD1306_State.Initialized = 1;
    SSD1306_State.DisplayOn = 1;
}

// BitDogLab: Calculate render area buffer length
void calculate_render_area_buffer_length(struct render_area *frame_area) {
    uint8_t width = frame_area->end_column - frame_area->start_column + 1;
    uint8_t pages = frame_area->end_page - frame_area->start_page + 1;
    ssd1306_buffer_length = width * pages;
    printf("Buffer length calculado: %d bytes\n", ssd1306_buffer_length);
}

// BitDogLab: Render on display
void render_on_display(uint8_t *ssd, struct render_area *frame_area) {
    // Set column address
    ssd1306_write_cmd(0x21);
    ssd1306_write_cmd(frame_area->start_column);
    ssd1306_write_cmd(frame_area->end_column);
    
    // Set page address
    ssd1306_write_cmd(0x22);
    ssd1306_write_cmd(frame_area->start_page);
    ssd1306_write_cmd(frame_area->end_page);
    
    // Send data
    ssd1306_write_data_block(ssd, ssd1306_buffer_length);
}

// BitDogLab: Set pixel function
void ssd1306_set_pixel(uint8_t *ssd, int x, int y, bool set) {
    if (x < 0 || x >= ssd1306_width || y < 0 || y >= ssd1306_height) {
        return;
    }
    
    int page = y / 8;
    int bit = y % 8;
    int index = x + (page * ssd1306_width);
    
    if (set) {
        ssd[index] |= (1 << bit);
    } else {
        ssd[index] &= ~(1 << bit);
    }
}

// BitDogLab: Draw character function
void ssd1306_draw_char(uint8_t *ssd, int16_t x, int16_t y, char ch) {
    if (x > ssd1306_width - 8 || y > ssd1306_height - 8) {
        return;
    }
    
    // Font básico 8x8 para caracteres ASCII
    const uint8_t font_8x8[96][8] = {
        {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // ' ' (espaço)
        {0x18, 0x3C, 0x3C, 0x18, 0x18, 0x00, 0x18, 0x00}, // '!'
        {0x36, 0x36, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // '"'
        {0x36, 0x36, 0x7F, 0x36, 0x7F, 0x36, 0x36, 0x00}, // '#'
        {0x0C, 0x3E, 0x03, 0x1E, 0x30, 0x1F, 0x0C, 0x00}, // '$'
        {0x00, 0x63, 0x33, 0x18, 0x0C, 0x66, 0x63, 0x00}, // '%'
        {0x1C, 0x36, 0x1C, 0x6E, 0x3B, 0x33, 0x6E, 0x00}, // '&'
        {0x06, 0x06, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00}, // '''
        {0x18, 0x0C, 0x06, 0x06, 0x06, 0x0C, 0x18, 0x00}, // '('
        {0x06, 0x0C, 0x18, 0x18, 0x18, 0x0C, 0x06, 0x00}, // ')'
        {0x00, 0x66, 0x3C, 0xFF, 0x3C, 0x66, 0x00, 0x00}, // '*'
        {0x00, 0x0C, 0x0C, 0x3F, 0x0C, 0x0C, 0x00, 0x00}, // '+'
        {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x06, 0x00}, // ','
        {0x00, 0x00, 0x00, 0x3F, 0x00, 0x00, 0x00, 0x00}, // '-'
        {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C, 0x00}, // '.'
        {0x60, 0x30, 0x18, 0x0C, 0x06, 0x03, 0x01, 0x00}, // '/'
        {0x3E, 0x63, 0x73, 0x7B, 0x6F, 0x67, 0x3E, 0x00}, // '0'
        {0x0C, 0x0E, 0x0C, 0x0C, 0x0C, 0x0C, 0x3F, 0x00}, // '1'
        {0x1E, 0x33, 0x30, 0x1C, 0x06, 0x33, 0x3F, 0x00}, // '2'
        {0x1E, 0x33, 0x30, 0x1C, 0x30, 0x33, 0x1E, 0x00}, // '3'
        {0x38, 0x3C, 0x36, 0x33, 0x7F, 0x30, 0x78, 0x00}, // '4'
        {0x3F, 0x03, 0x1F, 0x30, 0x30, 0x33, 0x1E, 0x00}, // '5'
        {0x1C, 0x06, 0x03, 0x1F, 0x33, 0x33, 0x1E, 0x00}, // '6'
        {0x3F, 0x33, 0x30, 0x18, 0x0C, 0x0C, 0x0C, 0x00}, // '7'
        {0x1E, 0x33, 0x33, 0x1E, 0x33, 0x33, 0x1E, 0x00}, // '8'
        {0x1E, 0x33, 0x33, 0x3E, 0x30, 0x18, 0x0E, 0x00}, // '9'
        // Adicione mais caracteres conforme necessário para A-Z, a-z
        {0x1C, 0x36, 0x63, 0x7F, 0x63, 0x63, 0x63, 0x00}, // 'A'
        {0x3F, 0x66, 0x66, 0x3E, 0x66, 0x66, 0x3F, 0x00}, // 'B'
        {0x3C, 0x66, 0x03, 0x03, 0x03, 0x66, 0x3C, 0x00}, // 'C'
        {0x1F, 0x36, 0x66, 0x66, 0x66, 0x36, 0x1F, 0x00}, // 'D'
        {0x7F, 0x46, 0x16, 0x1E, 0x16, 0x46, 0x7F, 0x00}, // 'E'
        {0x7F, 0x46, 0x16, 0x1E, 0x16, 0x06, 0x0F, 0x00}, // 'F'
        {0x3C, 0x66, 0x03, 0x03, 0x73, 0x66, 0x7C, 0x00}, // 'G'
        {0x63, 0x63, 0x63, 0x7F, 0x63, 0x63, 0x63, 0x00}, // 'H'
        {0x3C, 0x18, 0x18, 0x18, 0x18, 0x18, 0x3C, 0x00}, // 'I'
        {0x78, 0x30, 0x30, 0x30, 0x33, 0x33, 0x1E, 0x00}, // 'J'
        {0x67, 0x66, 0x36, 0x1E, 0x36, 0x66, 0x67, 0x00}, // 'K'
        {0x0F, 0x06, 0x06, 0x06, 0x46, 0x66, 0x7F, 0x00}, // 'L'
        {0x63, 0x77, 0x7F, 0x7F, 0x6B, 0x63, 0x63, 0x00}, // 'M'
        {0x63, 0x67, 0x6F, 0x7B, 0x73, 0x63, 0x63, 0x00}, // 'N'
        {0x1C, 0x36, 0x63, 0x63, 0x63, 0x36, 0x1C, 0x00}, // 'O'
        {0x3F, 0x66, 0x66, 0x3E, 0x06, 0x06, 0x0F, 0x00}, // 'P'
        {0x1E, 0x33, 0x33, 0x33, 0x3B, 0x1E, 0x38, 0x00}, // 'Q'
        {0x3F, 0x66, 0x66, 0x3E, 0x36, 0x66, 0x67, 0x00}, // 'R'
        {0x1E, 0x33, 0x07, 0x0E, 0x38, 0x33, 0x1E, 0x00}, // 'S'
        {0x3F, 0x2D, 0x0C, 0x0C, 0x0C, 0x0C, 0x1E, 0x00}, // 'T'
        {0x33, 0x33, 0x33, 0x33, 0x33, 0x33, 0x3F, 0x00}, // 'U'
        {0x33, 0x33, 0x33, 0x33, 0x33, 0x1E, 0x0C, 0x00}, // 'V'
        {0x63, 0x63, 0x63, 0x6B, 0x7F, 0x77, 0x63, 0x00}, // 'W'
        {0x63, 0x63, 0x36, 0x1C, 0x1C, 0x36, 0x63, 0x00}, // 'X'
        {0x33, 0x33, 0x33, 0x1E, 0x0C, 0x0C, 0x1E, 0x00}, // 'Y'
        {0x7F, 0x63, 0x31, 0x18, 0x4C, 0x66, 0x7F, 0x00}, // 'Z'
    };
    
    int char_index = ch - 32; // ASCII offset
    if (char_index < 0 || char_index >= 96) {
        char_index = 0; // Default to space
    }
    
    for (int i = 0; i < 8; i++) {
        uint8_t line = font_8x8[char_index][i];
        for (int j = 0; j < 8; j++) {
            bool pixel = (line & (0x80 >> j)) != 0;
            ssd1306_set_pixel(ssd, x + j, y + i, pixel);
        }
    }
}

// BitDogLab: Draw string function (seguindo padrão oficial)
void ssd1306_draw_string(uint8_t *ssd, int16_t x, int16_t y, char *string) {
    if (x > ssd1306_width - 8 || y > ssd1306_height - 8) {
        return;
    }

    while (*string) {
        ssd1306_draw_char(ssd, x, y, *string++);
        x += 8;
        if (x > ssd1306_width - 8) {
            break;
        }
    }
}

// BitDogLab: Draw line function (Algoritmo de Bresenham)
void ssd1306_draw_line(uint8_t *ssd, int x_0, int y_0, int x_1, int y_1, bool set) {
    int dx = abs(x_1 - x_0);
    int dy = -abs(y_1 - y_0);
    int sx = x_0 < x_1 ? 1 : -1;
    int sy = y_0 < y_1 ? 1 : -1;
    int error = dx + dy;
    int error_2;

    while (true) {
        ssd1306_set_pixel(ssd, x_0, y_0, set);
        if (x_0 == x_1 && y_0 == y_1) {
            break;
        }

        error_2 = 2 * error;

        if (error_2 >= dy) {
            error += dy;
            x_0 += sx;
        }
        if (error_2 <= dx) {
            error += dx;
            y_0 += sy;
        }
    }
}

// BitDogLab: Bitmap functions
void ssd1306_init_bm(ssd1306_t *ssd, uint8_t width, uint8_t height, bool external_vcc, uint8_t i2c_addr, i2c_inst_t *i2c_port) {
    ssd->width = width;
    ssd->height = height;
    ssd->external_vcc = external_vcc;
    ssd->i2c_addr = i2c_addr;
    ssd->i2c_port = i2c_port;
    ssd->bufsize = (width * height / 8) + 1; // +1 para o byte de comando
    ssd->ram_buffer = malloc(ssd->bufsize);
    if (ssd->ram_buffer) {
        ssd->ram_buffer[0] = 0x40; // Data command
        memset(&ssd->ram_buffer[1], 0, ssd->bufsize - 1);
    }
}

void ssd1306_config(ssd1306_t *ssd) {
    // Configuração já feita em ssd1306_init()
    printf("SSD1306 bitmap configurado!\n");
}

void ssd1306_draw_bitmap(ssd1306_t *ssd, const uint8_t *bitmap) {
    if (ssd->ram_buffer && bitmap) {
        for (int i = 0; i < ssd->bufsize - 1; i++) {
            ssd->ram_buffer[i + 1] = bitmap[i];
        }
        ssd1306_send_data(ssd);
    }
}

void ssd1306_send_data(ssd1306_t *ssd) {
    if (ssd->ram_buffer) {
        i2c_write_blocking(ssd->i2c_port, ssd->i2c_addr, ssd->ram_buffer, ssd->bufsize, false);
    }
}

// Funções de compatibilidade com o sistema atual
void ssd1306_Fill(SSD1306_COLOR color) {
    memset(SSD1306_Buffer, (color == Black) ? 0x00 : 0xFF, sizeof(SSD1306_Buffer));
}

void ssd1306_UpdateScreen(void) {
    struct render_area frame_area = {
        .start_column = 0,
        .end_column = ssd1306_width - 1,
        .start_page = 0,
        .end_page = ssd1306_n_pages - 1
    };
    
    calculate_render_area_buffer_length(&frame_area);
    render_on_display(SSD1306_Buffer, &frame_area);
}

void ssd1306_DrawPixel(uint8_t x, uint8_t y, SSD1306_COLOR color) {
    ssd1306_set_pixel(SSD1306_Buffer, x, y, (color == White));
}

char ssd1306_WriteChar(char ch, SSD1306_Font_t Font, SSD1306_COLOR color) {
    // Implementação básica usando função BitDogLab
    ssd1306_draw_char(SSD1306_Buffer, SSD1306_State.CurrentX, SSD1306_State.CurrentY, ch);
    SSD1306_State.CurrentX += 8;
    return ch;
}

char ssd1306_WriteString(char* str, SSD1306_Font_t Font, SSD1306_COLOR color) {
    ssd1306_draw_string(SSD1306_Buffer, SSD1306_State.CurrentX, SSD1306_State.CurrentY, str);
    SSD1306_State.CurrentX += strlen(str) * 8;
    return *str;
}

void ssd1306_SetCursor(uint8_t x, uint8_t y) {
    SSD1306_State.CurrentX = x;
    SSD1306_State.CurrentY = y;
}

void ssd1306_SetContrast(const uint8_t value) {
    ssd1306_write_cmd(0x81);
    ssd1306_write_cmd(value);
}

void ssd1306_SetDisplayOn(const uint8_t on) {
    if (on) {
        ssd1306_write_cmd(0xAF);
        SSD1306_State.DisplayOn = 1;
    } else {
        ssd1306_write_cmd(0xAE);
        SSD1306_State.DisplayOn = 0;
    }
}

uint8_t ssd1306_GetDisplayOn() {
    return SSD1306_State.DisplayOn;
}