/**
 * BitDogLab SSD1306 Configuration
 * Configuração específica seguindo o padrão BitDogLab fornecido
 */

#ifndef __SSD1306_CONF_H__
#define __SSD1306_CONF_H__

// Choose a bus
#define SSD1306_USE_I2C 
//#define SSD1306_USE_SPI

// BitDogLab I2C Configuration (seguindo o exemplo fornecido)
#define SSD1306_I2C_PORT        i2c1        // Usando i2c1 como no exemplo
#define SSD1306_I2C_ADDR        0x3C        // Endereço padrão SSD1306

// Mirror the screen if needed
// #define SSD1306_MIRROR_VERT
// #define SSD1306_MIRROR_HORIZ

// Set inverse color if needed
// # define SSD1306_INVERSE_COLOR

// Include only needed fonts
#define SSD1306_INCLUDE_FONT_6x8
#define SSD1306_INCLUDE_FONT_7x10
#define SSD1306_INCLUDE_FONT_11x18
#define SSD1306_INCLUDE_FONT_16x26
#define SSD1306_INCLUDE_FONT_16x24
#define SSD1306_INCLUDE_FONT_16x15

// BitDogLab display dimensions
#define SSD1306_WIDTH           128
#define SSD1306_HEIGHT          64

// If your screen horizontal axis does not start
// in column 0 you can use this define to
// adjust the horizontal offset
// #define SSD1306_X_OFFSET

#endif /* __SSD1306_CONF_H__ */