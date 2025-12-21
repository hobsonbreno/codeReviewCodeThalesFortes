#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "../inc/ssd1306.h"
#include "../inc/mpu6050.h"
#include "../inc/aht10.h"
#include "../inc/servo.h"

int main()
{
    stdio_init_all();
    
    printf("=== SISTEMA AQUARIO COMPLETO COM DISPLAY OLED ===\n");
    printf("Inicializando sensores...\n");

    // Inicializar todos os sistemas de sensores
    if (!water_level_init()) {
        printf("ERRO: MPU-6050 não inicializou!\n");
    }
    
    if (!aht10_init()) {
        printf("ERRO: AHT10 não inicializou!\n");
    }
    
    if (!feed_control_init()) {
        printf("ERRO: Servo motor não inicializou!\n");
    }
    
    environmental_control_init();

    // Inicializar OLED usando nossa implementação BitDogLab
    ssd1306_init();
    
    // Preparar área de renderização (padrão BitDogLab)
    struct render_area frame_area = {
        .start_column = 0,
        .end_column = ssd1306_width - 1,
        .start_page = 0,
        .end_page = ssd1306_n_pages - 1
    };
    
    calculate_render_area_buffer_length(&frame_area);
    
    // Buffer para o display
    uint8_t ssd[ssd1306_buffer_length];
    
    printf("Display inicializado! Mostrando dados dos sensores...\n");
    
    // Tela de inicialização
    memset(ssd, 0, ssd1306_buffer_length);
    ssd1306_draw_string(ssd, 5, 5, "AQUARIO SMART");
    ssd1306_draw_string(ssd, 10, 20, "Inicializando...");
    ssd1306_draw_string(ssd, 5, 35, "MPU+AHT+SERVO+OLED");
    render_on_display(ssd, &frame_area);
    sleep_ms(3000);
    
    // Calibração do MPU-6050
    printf("=== CALIBRAÇÃO MPU-6050 ===\n");
    for (int i = 3; i > 0; i--) {
        memset(ssd, 0, ssd1306_buffer_length);
        ssd1306_draw_string(ssd, 10, 10, "CALIBRACAO");
        ssd1306_draw_string(ssd, 5, 25, "Pos. boia fundo");
        
        char countdown[16];
        snprintf(countdown, sizeof(countdown), "%d segundos", i);
        ssd1306_draw_string(ssd, 20, 45, countdown);
        render_on_display(ssd, &frame_area);
        sleep_ms(1000);
    }
    
    // Executar calibração
    memset(ssd, 0, ssd1306_buffer_length);
    ssd1306_draw_string(ssd, 15, 25, "CALIBRANDO...");
    render_on_display(ssd, &frame_area);
    
    if (water_level_calibrate_zero()) {
        memset(ssd, 0, ssd1306_buffer_length);
        ssd1306_draw_string(ssd, 15, 25, "CALIBRADO!");
        render_on_display(ssd, &frame_area);
        sleep_ms(1500);
    }
    
    uint32_t count = 0;
    int display_mode = 0;
    char buffer[32];
    uint32_t last_feed_check = 0;

    while (true) {
        // Ler dados dos sensores
        mpu6050_accel_g_t accel;
        bool mpu_ok = mpu6050_read_accel_g(&accel);
        float angle = water_level_get_angle();
        water_level_t level = water_level_read();
        
        aht10_reading_t env_data;
        bool aht_ok = aht10_read_data(&env_data);
        environmental_control_t env_control = environmental_get_status();
        
        servo_control_t feed_status = feed_get_status();
        
        // Atualizar controle ambiental
        if (aht_ok) {
            environmental_control_update(&env_data);
            env_control = environmental_get_status(); // Atualizar status
        }
        
        // Verificar alimentação automática
        uint32_t current_time = to_ms_since_boot(get_absolute_time());
        if (current_time - last_feed_check > 30000) {
            feed_control_update();
            last_feed_check = current_time;
        }
        
        // Limpar display
        memset(ssd, 0, ssd1306_buffer_length);
        
        // === EXIBIR DADOS NO FORMATO SOLICITADO ===
        switch (display_mode % 4) {
            case 0: // Tela 1: Sistema + MPU-6050
                snprintf(buffer, sizeof(buffer), "Aquario #%lu", count);
                ssd1306_draw_string(ssd, 5, 0, buffer);
                
                if (mpu_ok) {
                    snprintf(buffer, sizeof(buffer), "X:%.3f Y:%.3f Z:%.3f", accel.x, accel.y, accel.z);
                    ssd1306_draw_string(ssd, 0, 12, buffer);
                    
                    snprintf(buffer, sizeof(buffer), "Ang:%.1f°", angle);
                    ssd1306_draw_string(ssd, 0, 24, buffer);
                } else {
                    ssd1306_draw_string(ssd, 10, 18, "MPU-6050: ERRO");
                }
                break;
                
            case 1: // Tela 2: Nível de água
                ssd1306_draw_string(ssd, 15, 0, "NIVEL H2O");
                
                if (level.is_calibrated && mpu_ok) {
                    snprintf(buffer, sizeof(buffer), "%.1fcm | %.1fL", level.height_cm, level.volume_liters);
                    ssd1306_draw_string(ssd, 5, 15, buffer);
                    
                    snprintf(buffer, sizeof(buffer), "%.0f%%", level.percentage);
                    ssd1306_draw_string(ssd, 45, 30, buffer);
                } else {
                    ssd1306_draw_string(ssd, 5, 20, "NAO CALIBRADO");
                }
                break;
                
            case 2: // Tela 3: AHT10 + Controle ambiental
                ssd1306_draw_string(ssd, 5, 0, "AMBIENTE");
                
                if (aht_ok) {
                    snprintf(buffer, sizeof(buffer), "T:%.1fC U:%.1f%%", env_data.temperature_c, env_data.humidity_percent);
                    ssd1306_draw_string(ssd, 0, 12, buffer);
                    
                    snprintf(buffer, sizeof(buffer), "Fan:%s T-Al:%s", 
                             env_control.fan_enabled ? "ON" : "OFF",
                             env_control.temp_alarm ? "SIM" : "NAO");
                    ssd1306_draw_string(ssd, 0, 24, buffer);
                    
                    snprintf(buffer, sizeof(buffer), "U-Al:%s", env_control.humidity_alarm ? "SIM" : "NAO");
                    ssd1306_draw_string(ssd, 0, 36, buffer);
                    
                    // Mostrar alerta de ventilador se ativo
                    if (env_control.fan_enabled && env_control.temp_alarm) {
                        ssd1306_draw_string(ssd, 0, 48, "VENTILADOR LIGADO!");
                    }
                } else {
                    ssd1306_draw_string(ssd, 15, 25, "AHT10: ERRO");
                }
                break;
                
            case 3: // Tela 4: Status geral compacto
                ssd1306_draw_string(ssd, 10, 0, "STATUS GERAL");
                
                // Linha 1: Sensores
                snprintf(buffer, sizeof(buffer), "MPU:%s AHT:%s", 
                         mpu_ok ? "OK" : "ER", aht_ok ? "OK" : "ER");
                ssd1306_draw_string(ssd, 0, 12, buffer);
                
                // Linha 2: Temperatura e umidade compacto
                if (aht_ok) {
                    snprintf(buffer, sizeof(buffer), "%.1fC %.0f%% F:%s", 
                             env_data.temperature_c, env_data.humidity_percent,
                             env_control.fan_enabled ? "ON" : "OFF");
                    ssd1306_draw_string(ssd, 0, 24, buffer);
                }
                
                // Linha 3: Nível de água
                if (level.is_calibrated && mpu_ok) {
                    snprintf(buffer, sizeof(buffer), "H2O:%.1fcm %.0f%%", level.height_cm, level.percentage);
                    ssd1306_draw_string(ssd, 0, 36, buffer);
                }
                
                // Linha 4: Servo
                snprintf(buffer, sizeof(buffer), "Feed:%lu Auto:%s", 
                         feed_status.feed_count, 
                         feed_status.auto_feed_enabled ? "ON" : "OFF");
                ssd1306_draw_string(ssd, 0, 48, buffer);
                break;
        }
        
        // Indicador de tela
        snprintf(buffer, sizeof(buffer), "%d/4", (display_mode % 4) + 1);
        ssd1306_draw_string(ssd, 110, 0, buffer);
        
        // Atualizar display
        render_on_display(ssd, &frame_area);
        
        // === DADOS NO SERIAL (FORMATO SOLICITADO) ===
        printf("=== Sistema Aquario Completo #%lu ===\n", count);
        
        if (mpu_ok) {
            printf("MPU-6050: X:%.3f Y:%.3f Z:%.3f (g) | Ang:%.1f°\n", 
                   accel.x, accel.y, accel.z, angle);
            if (level.is_calibrated) {
                printf("Nivel: %.1fcm | %.1fL | %.0f%%\n", 
                       level.height_cm, level.volume_liters, level.percentage);
            }
        } else {
            printf("MPU-6050: ERRO na leitura\n");
        }
        
        if (aht_ok) {
            printf("AHT10: Temp:%.1f°C | Umid:%.1f%%\n", 
                   env_data.temperature_c, env_data.humidity_percent);
            printf("Controle: Ventilador:%s | Alarme-T:%s | Alarme-U:%s\n",
                   env_control.fan_enabled ? "ON" : "OFF",
                   env_control.temp_alarm ? "SIM" : "NAO",
                   env_control.humidity_alarm ? "SIM" : "NAO");
                   
            // Mostrar alerta especial de ventilador
            if (env_control.fan_enabled && env_control.temp_alarm) {
                printf("🌡️ VENTILADOR LIGADO - Temp: %.1f°C\n", env_data.temperature_c);
            }
        } else {
            printf("AHT10: ERRO na leitura\n");
        }
        
        printf("Servo: Feeds:%lu | Auto:%s\n", 
               feed_status.feed_count, 
               feed_status.auto_feed_enabled ? "ON" : "OFF");
        printf("----------------------------------\n");
        
        count++;
        display_mode++;
        sleep_ms(3000); // Trocar tela a cada 3 segundos
    }
}