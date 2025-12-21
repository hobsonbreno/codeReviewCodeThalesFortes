#ifndef __SSD1306_H__
#define __SSD1306_H__

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "hardware/i2c.h"

#ifdef __cplusplus
extern "C" {
#endif

// BitDogLab Configuration (seguindo padrão oficial)
#define ssd1306_i2c_clock 400  // 400kHz como no exemplo BitDogLab
#define ssd1306_width 128      // Largura do display
#define ssd1306_height 64      // Altura do display
#define ssd1306_n_pages 8      // Número de páginas (64/8 = 8)

// Buffer length calculation
extern uint16_t ssd1306_buffer_length;

// BitDogLab render area structure
struct render_area {
    uint8_t start_column;
    uint8_t end_column;
    uint8_t start_page;
    uint8_t end_page;
};

// BitDogLab ssd1306_t structure para bitmaps
typedef struct {
    uint8_t *ram_buffer;
    uint16_t bufsize;
    uint8_t width;
    uint8_t height;
    bool external_vcc;
    uint8_t i2c_addr;
    i2c_inst_t *i2c_port;
} ssd1306_t;

// BitDogLab Functions (seguindo exatamente o padrão fornecido)
void ssd1306_init(void);
void calculate_render_area_buffer_length(struct render_area *frame_area);
void render_on_display(uint8_t *ssd, struct render_area *frame_area);

// Funções de desenho BitDogLab
void ssd1306_draw_string(uint8_t *ssd, int16_t x, int16_t y, char *string);
void ssd1306_draw_char(uint8_t *ssd, int16_t x, int16_t y, char ch);
void ssd1306_draw_line(uint8_t *ssd, int x_0, int y_0, int x_1, int y_1, bool set);
void ssd1306_set_pixel(uint8_t *ssd, int x, int y, bool set);

// Funções de bitmap BitDogLab
void ssd1306_init_bm(ssd1306_t *ssd, uint8_t width, uint8_t height, bool external_vcc, uint8_t i2c_addr, i2c_inst_t *i2c_port);
void ssd1306_config(ssd1306_t *ssd);
void ssd1306_draw_bitmap(ssd1306_t *ssd, const uint8_t *bitmap);
void ssd1306_send_data(ssd1306_t *ssd);

// Compatibilidade com sistema atual
typedef enum {
    Black = 0x00, // Black color, no pixel
    White = 0x01  // Pixel is set. Color depends on OLED
} SSD1306_COLOR;

typedef enum {
    SSD1306_OK = 0x00,
    SSD1306_ERR = 0x01  // Generic error.
} SSD1306_Error_t;

typedef struct {
    uint16_t CurrentX;
    uint16_t CurrentY;
    uint8_t Initialized;
    uint8_t DisplayOn;
} SSD1306_t;

typedef struct {
    uint8_t x;
    uint8_t y;
} SSD1306_VERTEX;

typedef struct {
	const uint8_t width;                /**< Font width in pixels */
	const uint8_t height;               /**< Font height in pixels */
	const uint16_t *const data;         /**< Pointer to font data array */
    const uint8_t *const char_width;    /**< Proportional character width in pixels (NULL for monospaced) */
} SSD1306_Font_t;

// Funções de compatibilidade com sistema existente
void ssd1306_Fill(SSD1306_COLOR color);
void ssd1306_UpdateScreen(void);
void ssd1306_DrawPixel(uint8_t x, uint8_t y, SSD1306_COLOR color);
char ssd1306_WriteChar(char ch, SSD1306_Font_t Font, SSD1306_COLOR color);
char ssd1306_WriteString(char* str, SSD1306_Font_t Font, SSD1306_COLOR color);
void ssd1306_SetCursor(uint8_t x, uint8_t y);
void ssd1306_SetContrast(const uint8_t value);
void ssd1306_SetDisplayOn(const uint8_t on);
uint8_t ssd1306_GetDisplayOn();

#ifdef __cplusplus
}
#endif

#endif /* __SSD1306_H__ */