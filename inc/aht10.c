#include "aht10.h"
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include <stdio.h>
#include <string.h>

// Static variables for environmental control
static bool aht10_initialized = false;
static environmental_control_t env_control = {0};
static uint32_t fan_start_time = 0;

// I2C Helper Functions
static bool aht10_write_command(uint8_t cmd, uint8_t *data, size_t len) {
    uint8_t buffer[8];
    buffer[0] = cmd;
    
    if (data && len > 0) {
        memcpy(&buffer[1], data, len);
        len++;
    } else {
        len = 1;
    }
    
    int result = i2c_write_blocking(AHT10_I2C_PORT, AHT10_I2C_ADDR, buffer, len, false);
    return result == len;
}

static bool aht10_read_bytes(uint8_t *buffer, size_t len) {
    int result = i2c_read_blocking(AHT10_I2C_PORT, AHT10_I2C_ADDR, buffer, len, false);
    return result == len;
}

// AHT10 Core Functions
bool aht10_init(void) {
    if (aht10_initialized) return true;
    
    // Initialize I2C0 for AHT10
    i2c_init(AHT10_I2C_PORT, AHT10_I2C_SPEED);
    
    // Configure GPIO pins
    gpio_set_function(AHT10_I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(AHT10_I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(AHT10_I2C_SDA);
    gpio_pull_up(AHT10_I2C_SCL);
    
    sleep_ms(100);
    
    // Soft reset first
    if (!aht10_soft_reset()) {
        printf("ERRO: Falha no reset do AHT10\n");
        return false;
    }
    
    sleep_ms(20);
    
    // Initialize AHT10
    uint8_t init_data[2] = {0x08, 0x00};
    if (!aht10_write_command(AHT10_CMD_INIT, init_data, 2)) {
        printf("ERRO: Falha na inicialização do AHT10\n");
        return false;
    }
    
    sleep_ms(10);
    
    // Check if calibrated
    uint8_t status;
    if (!aht10_read_bytes(&status, 1)) {
        printf("ERRO: Não foi possível ler status do AHT10\n");
        return false;
    }
    
    if (!(status & AHT10_STATUS_CALIBRATED)) {
        printf("AVISO: AHT10 não está calibrado\n");
    }
    
    aht10_initialized = true;
    printf("AHT10 inicializado com sucesso nos pinos SDA=%d, SCL=%d\n", 
           AHT10_I2C_SDA, AHT10_I2C_SCL);
    
    return true;
}

bool aht10_soft_reset(void) {
    return aht10_write_command(AHT10_CMD_SOFT_RESET, NULL, 0);
}

bool aht10_trigger_measurement(void) {
    if (!aht10_initialized) return false;
    
    uint8_t trigger_data[2] = {0x33, 0x00};
    return aht10_write_command(AHT10_CMD_TRIGGER, trigger_data, 2);
}

bool aht10_is_busy(void) {
    uint8_t status;
    if (!aht10_read_bytes(&status, 1)) {
        return true; // Assume busy if can't read
    }
    return (status & AHT10_STATUS_BUSY) != 0;
}

bool aht10_read_data(aht10_reading_t *reading) {
    if (!reading || !aht10_initialized) return false;
    
    // Trigger measurement
    if (!aht10_trigger_measurement()) {
        return false;
    }
    
    // Wait for measurement to complete
    sleep_ms(80); // AHT10 measurement time
    
    // Wait until not busy
    int timeout = 100;
    while (aht10_is_busy() && timeout-- > 0) {
        sleep_ms(1);
    }
    
    if (timeout <= 0) {
        printf("ERRO: AHT10 timeout na medição\n");
        return false;
    }
    
    // Read 6 bytes of data
    uint8_t data[6];
    if (!aht10_read_bytes(data, 6)) {
        return false;
    }
    
    // Check status byte
    if (data[0] & AHT10_STATUS_BUSY) {
        return false;
    }
    
    // Convert raw data to temperature and humidity
    uint32_t raw_humidity = ((uint32_t)data[1] << 12) | ((uint32_t)data[2] << 4) | (data[3] >> 4);
    uint32_t raw_temperature = (((uint32_t)data[3] & 0x0F) << 16) | ((uint32_t)data[4] << 8) | data[5];
    
    reading->humidity_percent = aht10_raw_to_humidity(raw_humidity);
    reading->temperature_c = aht10_raw_to_temperature(raw_temperature);
    reading->is_valid = aht10_validate_reading(reading);
    reading->timestamp_ms = to_ms_since_boot(get_absolute_time());
    
    return reading->is_valid;
}

// Environmental Control Functions
bool environmental_control_init(void) {
    memset(&env_control, 0, sizeof(env_control));
    env_control.temp_setpoint = TEMP_TARGET;
    
    printf("Controle ambiental inicializado\n");
    printf("Limite temperatura: %.1f°C\n", TEMP_THRESHOLD_HIGH);
    printf("Temperatura alvo: %.1f°C\n", TEMP_TARGET);
    printf("Umidade ideal: %.0f%% - %.0f%%\n", HUMIDITY_MIN, HUMIDITY_MAX);
    
    return true;
}

void environmental_control_update(const aht10_reading_t *reading) {
    if (!reading || !reading->is_valid) return;
    
    uint32_t current_time = to_ms_since_boot(get_absolute_time());
    
    // Temperature control logic
    bool should_enable_fan = false;
    
    if (reading->temperature_c > TEMP_THRESHOLD_HIGH) {
        should_enable_fan = true;
        env_control.temp_alarm = true;
    } else if (reading->temperature_c < (TEMP_TARGET - TEMP_HYSTERESIS)) {
        should_enable_fan = false;
        env_control.temp_alarm = false;
    } else {
        // Manter estado atual na zona de histerese
        should_enable_fan = env_control.fan_enabled;
    }
    
    // Humidity alarm
    env_control.humidity_alarm = (reading->humidity_percent < HUMIDITY_MIN) || 
                                (reading->humidity_percent > HUMIDITY_MAX);
    
    // Update fan control
    if (should_enable_fan != env_control.fan_enabled) {
        environmental_set_fan(should_enable_fan);
        
        if (should_enable_fan) {
            fan_start_time = current_time;
            printf("🌡️ VENTILADOR LIGADO - Temp: %.1f°C\n", reading->temperature_c);
        } else {
            env_control.fan_runtime_ms += (current_time - fan_start_time);
            printf("🌡️ VENTILADOR DESLIGADO - Temp: %.1f°C\n", reading->temperature_c);
        }
    }
    
    // Update runtime if fan is running
    if (env_control.fan_enabled) {
        env_control.fan_runtime_ms = (current_time - fan_start_time);
    }
}

environmental_control_t environmental_get_status(void) {
    return env_control;
}

void environmental_set_fan(bool enable) {
    env_control.fan_enabled = enable;
    // Aqui você pode adicionar controle de GPIO para o ventilador
    // Por exemplo: gpio_put(FAN_PIN, enable);
}

// Utility Functions
float aht10_raw_to_temperature(uint32_t raw) {
    // AHT10 temperature conversion formula
    return ((float)raw / 1048576.0f) * 200.0f - 50.0f;
}

float aht10_raw_to_humidity(uint32_t raw) {
    // AHT10 humidity conversion formula
    return ((float)raw / 1048576.0f) * 100.0f;
}

bool aht10_validate_reading(const aht10_reading_t *reading) {
    if (!reading) return false;
    
    // Check temperature range (-40°C to +85°C)
    if (reading->temperature_c < -40.0f || reading->temperature_c > 85.0f) {
        return false;
    }
    
    // Check humidity range (0% to 100%)
    if (reading->humidity_percent < 0.0f || reading->humidity_percent > 100.0f) {
        return false;
    }
    
    return true;
}