#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/gpio.h"
#include "FreeRTOS.h"
#include "task.h"
#include "inc/ssd1306.h"
#include "inc/ssd1306_fonts.h"

#define LED_PIN 12
#define I2C_PORT i2c0
#define I2C_SDA 0
#define I2C_SCL 1
#define FUNC_I2C 3 

void led_task(void *pvParameters) {
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);
    while (true) {
        gpio_put(LED_PIN, 1);
        vTaskDelay(pdMS_TO_TICKS(200));
        gpio_put(LED_PIN, 0);
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

void uart_task(void *pvParameters) {
    int count = 0;
    while (true) {
        printf("Mensagem UART #%d: Sistema rodando com FreeRTOS!\n", count++);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}


void oled_task(void *pvParameters) {
    i2c_init(I2C_PORT, 400 * 1000);
    gpio_set_function(I2C_SDA, FUNC_I2C);
    gpio_set_function(I2C_SCL, FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);

    ssd1306_Init();
    ssd1306_Fill(Black);
    ssd1306_UpdateScreen();

    int blink = 0;
    char buffer[32];

    while (true) {
        ssd1306_Fill(Black);
        ssd1306_SetCursor(0, 10);
        snprintf(buffer, sizeof(buffer), "OLED ativo %d", blink);
        ssd1306_WriteString(buffer, Font_11x18, White);

        if (blink % 2 == 0) {
            ssd1306_SetCursor(0, 35);
            ssd1306_WriteString("Pisca ON", Font_11x18, White);
        } else {
            ssd1306_SetCursor(0, 35);
            ssd1306_WriteString("Pisca OFF", Font_11x18, White);
        }

        ssd1306_UpdateScreen();
        blink++;
        vTaskDelay(pdMS_TO_TICKS(700));
    }
}

int main() {
    stdio_init_all();
    while (!stdio_usb_connected()) {
        sleep_ms(100);
    }
    printf("Sistema iniciado com FreeRTOS\n");

    xTaskCreate(led_task, "LED_Task", 256, NULL, 1, NULL);
    xTaskCreate(uart_task, "UART_Task", 512, NULL, 1, NULL);
    xTaskCreate(oled_task, "OLED_Task", 1024, NULL, 1, NULL);

    vTaskStartScheduler();

    while (1) {}
}
