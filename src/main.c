#include <stdio.h>
#include <string.h>  // Para memset
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/gpio.h"
#include "FreeRTOS.h"
#include "task.h"
#include "../inc/ssd1306_simple.h"
#include <math.h>

#define LED_PIN 12
#define I2C_PORT i2c1
#define I2C_SDA 14
#define I2C_SCL 15

// Variáveis para simular dados dos sensores para teste
static float sim_temp = 24.5;
static float sim_humidity = 65.2;
static float sim_accel_x = 0.123;
static float sim_accel_y = 0.987;
static float sim_accel_z = 0.045;
static float sim_angle = 45.2;
static float sim_height = 12.5;
static float sim_volume = 5.0;
static float sim_percentage = 25.0;

void led_task(void *pvParameters) {
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);
    while (true) {
        gpio_put(LED_PIN, 1);
        vTaskDelay(pdMS_TO_TICKS(500));
        gpio_put(LED_PIN, 0);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void uart_task(void *pvParameters) {
    int count = 0;
    while (true) {
        printf("=== Sistema Aquario Completo #%d ===\n", count++);
        
        // Dados simulados MPU-6050
        printf("MPU-6050: X:%.3f Y:%.3f Z:%.3f (g) | Ang:%.1f°\n", 
               sim_accel_x, sim_accel_y, sim_accel_z, sim_angle);
        printf("Nivel: %.1fcm | %.1fL | %.0f%%\n", 
               sim_height, sim_volume, sim_percentage);
        
        // Dados simulados AHT10
        printf("AHT10: Temp:%.1f°C | Umid:%.1f%%\n", 
               sim_temp, sim_humidity);
        printf("Controle: Ventilador:%s | Alarme-T:%s | Alarme-U:%s\n",
               "OFF", "NAO", "NAO");
        
        // Dados simulados do Servo
        printf("Servo: Estado:%d | Pos:%d° | Feeds:%d | Auto:%s\n",
               0, 0, 0, "ON");
        
        printf("----------------------------------\n");
        
        // Atualizar dados simulados para variação
        sim_temp += 0.1;
        if (sim_temp > 30.0) sim_temp = 20.0;
        sim_humidity += 0.5;
        if (sim_humidity > 80.0) sim_humidity = 40.0;
        
        vTaskDelay(pdMS_TO_TICKS(4000));
    }
}

void display_task(void *pvParameters) {
    // Inicializar I2C para o display
    printf("Inicializando I2C para display OLED...\n");
    i2c_init(I2C_PORT, 400000);
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);
    
    printf("Inicializando display SSD1306...\n");
    ssd1306_init(I2C_PORT);
    
    // Teste inicial do display
    ssd1306_clear();
    ssd1306_draw_string(5, 5, "AQUARIO SMART");
    ssd1306_draw_string(10, 20, "Inicializando...");
    ssd1306_show();
    vTaskDelay(pdMS_TO_TICKS(2000));
    
    printf("Display OLED inicializado com sucesso!\n");
    
    char buffer[32];
    int display_mode = 0;
    
    while (true) {
        ssd1306_clear();
        
        switch (display_mode % 5) {
            case 0: // MPU-6050 - Aceleração
                ssd1306_draw_string(5, 0, "MPU-6050 ACCEL");
                
                snprintf(buffer, sizeof(buffer), "X: %.3fg", sim_accel_x);
                ssd1306_draw_string(0, 12, buffer);
                
                snprintf(buffer, sizeof(buffer), "Y: %.3fg", sim_accel_y);
                ssd1306_draw_string(0, 24, buffer);
                
                snprintf(buffer, sizeof(buffer), "Z: %.3fg", sim_accel_z);
                ssd1306_draw_string(0, 36, buffer);
                
                float magnitude = sqrtf(sim_accel_x*sim_accel_x + sim_accel_y*sim_accel_y + sim_accel_z*sim_accel_z);
                snprintf(buffer, sizeof(buffer), "Mag: %.3f", magnitude);
                ssd1306_draw_string(0, 48, buffer);
                break;
                
            case 1: // Ângulo
                ssd1306_draw_string(30, 5, "ANGULO");
                
                snprintf(buffer, sizeof(buffer), "%.1f graus", sim_angle);
                ssd1306_draw_string(15, 30, buffer);
                break;
                
            case 2: // Nível de água
                ssd1306_draw_string(15, 0, "NIVEL H2O");
                
                snprintf(buffer, sizeof(buffer), "%.1f cm", sim_height);
                ssd1306_draw_string(20, 15, buffer);
                
                snprintf(buffer, sizeof(buffer), "%.1fL  %.0f%%", sim_volume, sim_percentage);
                ssd1306_draw_string(10, 35, buffer);
                break;
                
            case 3: // Temperatura
                ssd1306_draw_string(10, 0, "TEMPERATURA");
                
                snprintf(buffer, sizeof(buffer), "%.1f C", sim_temp);
                ssd1306_draw_string(20, 20, buffer);
                
                ssd1306_draw_string(0, 40, "Fan: OFF");
                break;
                
            case 4: // Umidade
                ssd1306_draw_string(25, 0, "UMIDADE");
                
                snprintf(buffer, sizeof(buffer), "%.1f %%", sim_humidity);
                ssd1306_draw_string(25, 20, buffer);
                
                ssd1306_draw_string(20, 40, "UMIDADE OK");
                break;
        }
        
        // Indicador de modo
        snprintf(buffer, sizeof(buffer), "%d/5", (display_mode % 5) + 1);
        ssd1306_draw_string(100, 0, buffer);
        
        ssd1306_show();
        display_mode++;
        
        // Atualizar dados simulados
        sim_temp += 0.1;
        if (sim_temp > 30.0) sim_temp = 20.0;
        sim_humidity += 0.2;
        if (sim_humidity > 80.0) sim_humidity = 40.0;
        sim_accel_x += 0.001;
        if (sim_accel_x > 0.2) sim_accel_x = 0.1;
        sim_angle += 0.5;
        if (sim_angle > 90.0) sim_angle = 0.0;
        
        vTaskDelay(pdMS_TO_TICKS(3000)); // Trocar tela a cada 3 segundos
    }
}

int main() {
    stdio_init_all();
    
    // Aguardar conexão USB (timeout de 5 segundos)
    for (int i = 0; i < 50 && !stdio_usb_connected(); i++) {
        sleep_ms(100);
    }
    
    printf("=== SISTEMA AQUARIO COMPLETO COM SERVO ===\n");
    printf("Hardware:\n");
    printf("- SSD1306: GPIO 14 (SDA) + GPIO 15 (SCL)\n");
    printf("- LED: GPIO 12\n");
    printf("Funcoes: Display OLED\n");

    // Criar tasks com stacks apropriados
    xTaskCreate(led_task, "LED", 256, NULL, 1, NULL);
    xTaskCreate(uart_task, "UART", 2048, NULL, 1, NULL);
    xTaskCreate(display_task, "Display", 4096, NULL, 2, NULL); // Stack ainda maior

    vTaskStartScheduler();
    while (1) {}
}
