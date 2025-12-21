#include "mpu6050.h"
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Static variables for water level system
static bool mpu6050_initialized = false;
static water_level_t current_water_level = {0};
static float calibration_angle = 0.0f;
static float angle_samples[WATER_LEVEL_SAMPLES] = {0};
static uint8_t sample_index = 0;

// I2C Helper Functions
static bool mpu6050_write_register(uint8_t reg, uint8_t value) {
    uint8_t data[2] = {reg, value};
    int result = i2c_write_blocking(MPU6050_I2C_PORT, MPU6050_I2C_ADDR, data, 2, false);
    return result == 2;
}

static bool mpu6050_read_register(uint8_t reg, uint8_t *value) {
    int result = i2c_write_blocking(MPU6050_I2C_PORT, MPU6050_I2C_ADDR, &reg, 1, true);
    if (result != 1) return false;
    
    result = i2c_read_blocking(MPU6050_I2C_PORT, MPU6050_I2C_ADDR, value, 1, false);
    return result == 1;
}

static bool mpu6050_read_registers(uint8_t reg, uint8_t *buffer, uint8_t len) {
    int result = i2c_write_blocking(MPU6050_I2C_PORT, MPU6050_I2C_ADDR, &reg, 1, true);
    if (result != 1) return false;
    
    result = i2c_read_blocking(MPU6050_I2C_PORT, MPU6050_I2C_ADDR, buffer, len, false);
    return result == len;
}

// MPU-6050 Core Functions
bool mpu6050_init(void) {
    if (mpu6050_initialized) return true;
    
    // Initialize I2C1 for MPU-6050 (compartilhado com SSD1306)
    i2c_init(MPU6050_I2C_PORT, MPU6050_I2C_SPEED);
    
    // Configure GPIO pins (mesmos do SSD1306 - i2c1)
    gpio_set_function(MPU6050_I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(MPU6050_I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(MPU6050_I2C_SDA);
    gpio_pull_up(MPU6050_I2C_SCL);
    
    sleep_ms(100);
    
    // Test connection
    if (!mpu6050_test_connection()) {
        printf("ERRO: MPU-6050 não encontrado no endereço 0x%02X\n", MPU6050_I2C_ADDR);
        return false;
    }
    
    // Wake up MPU-6050 (disable sleep mode)
    if (!mpu6050_write_register(MPU6050_PWR_MGMT_1, 0x00)) {
        printf("ERRO: Falha ao acordar MPU-6050\n");
        return false;
    }
    
    // Set sample rate divider (1kHz / (1 + 7) = 125Hz)
    mpu6050_write_register(MPU6050_SMPLRT_DIV, 0x07);
    
    // Configure accelerometer (±2g)
    mpu6050_write_register(MPU6050_ACCEL_CONFIG, 0x00);
    
    // Configure gyroscope (±250°/s)
    mpu6050_write_register(MPU6050_GYRO_CONFIG, 0x00);
    
    // Digital Low Pass Filter
    mpu6050_write_register(MPU6050_CONFIG, 0x03);
    
    sleep_ms(100);
    
    mpu6050_initialized = true;
    printf("MPU-6050 inicializado com sucesso nos pinos SDA=%d, SCL=%d (i2c1)\n", 
           MPU6050_I2C_SDA, MPU6050_I2C_SCL);
    
    return true;
}

bool mpu6050_test_connection(void) {
    uint8_t who_am_i;
    if (!mpu6050_read_register(MPU6050_WHO_AM_I, &who_am_i)) {
        return false;
    }
    return (who_am_i == 0x68);
}

bool mpu6050_read_accel_raw(mpu6050_accel_raw_t *accel) {
    if (!accel || !mpu6050_initialized) return false;
    
    uint8_t buffer[6];
    if (!mpu6050_read_registers(MPU6050_ACCEL_XOUT_H, buffer, 6)) {
        return false;
    }
    
    accel->x = (int16_t)((buffer[0] << 8) | buffer[1]);
    accel->y = (int16_t)((buffer[2] << 8) | buffer[3]);
    accel->z = (int16_t)((buffer[4] << 8) | buffer[5]);
    
    return true;
}

bool mpu6050_read_accel_g(mpu6050_accel_g_t *accel) {
    if (!accel) return false;
    
    mpu6050_accel_raw_t raw;
    if (!mpu6050_read_accel_raw(&raw)) {
        return false;
    }
    
    // Convert to g (±2g range, 16-bit)
    const float scale = 2.0f / 32768.0f;
    accel->x = raw.x * scale;
    accel->y = raw.y * scale;
    accel->z = raw.z * scale;
    
    return true;
}

// Water Level System Functions
bool water_level_init(void) {
    if (!mpu6050_init()) {
        return false;
    }
    
    // Initialize water level structure
    memset(&current_water_level, 0, sizeof(water_level_t));
    memset(angle_samples, 0, sizeof(angle_samples));
    sample_index = 0;
    calibration_angle = 0.0f;
    
    printf("Sistema de medição de nível de água inicializado\n");
    printf("Configuração: 0cm = 0L (0%%) | 50cm = 20L (100%%)\n");
    
    return true;
}

bool water_level_calibrate_zero(void) {
    if (!mpu6050_initialized) return false;
    
    printf("Iniciando calibração da posição zero...\n");
    printf("Posicione a boia no fundo do aquário (0cm) e aguarde...\n");
    
    float angle_sum = 0.0f;
    int valid_samples = 0;
    
    for (int i = 0; i < CALIBRATION_SAMPLES; i++) {
        mpu6050_accel_g_t accel;
        if (mpu6050_read_accel_g(&accel)) {
            float angle = mpu6050_calculate_tilt_angle(&accel);
            angle_sum += angle;
            valid_samples++;
        }
        sleep_ms(10);
        
        if (i % 20 == 0) {
            printf("Calibração: %d%%\n", (i * 100) / CALIBRATION_SAMPLES);
        }
    }
    
    if (valid_samples < CALIBRATION_SAMPLES / 2) {
        printf("ERRO: Calibração falhou - poucas amostras válidas\n");
        return false;
    }
    
    calibration_angle = angle_sum / valid_samples;
    current_water_level.is_calibrated = true;
    current_water_level.zero_position_angle = calibration_angle;
    
    printf("Calibração concluída!\n");
    printf("Ângulo de referência (0cm): %.2f graus\n", calibration_angle);
    
    return true;
}

water_level_t water_level_read(void) {
    if (!mpu6050_initialized || !current_water_level.is_calibrated) {
        return current_water_level;
    }
    
    float current_angle = water_level_get_angle();
    
    // Add to moving average
    angle_samples[sample_index] = current_angle;
    sample_index = (sample_index + 1) % WATER_LEVEL_SAMPLES;
    
    // Calculate moving average
    float angle_avg = 0.0f;
    for (int i = 0; i < WATER_LEVEL_SAMPLES; i++) {
        angle_avg += angle_samples[i];
    }
    angle_avg /= WATER_LEVEL_SAMPLES;
    
    // Convert to water level measurements
    current_water_level.height_cm = water_level_angle_to_height(angle_avg);
    current_water_level.volume_liters = water_level_height_to_volume(current_water_level.height_cm);
    current_water_level.percentage = water_level_height_to_percentage(current_water_level.height_cm);
    
    return current_water_level;
}

float water_level_get_angle(void) {
    mpu6050_accel_g_t accel;
    if (!mpu6050_read_accel_g(&accel)) {
        return 0.0f;
    }
    
    return mpu6050_calculate_tilt_angle(&accel);
}

void water_level_reset_calibration(void) {
    current_water_level.is_calibrated = false;
    calibration_angle = 0.0f;
    memset(angle_samples, 0, sizeof(angle_samples));
    sample_index = 0;
    printf("Calibração resetada. Execute water_level_calibrate_zero() novamente.\n");
}

// Utility Functions
float mpu6050_calculate_tilt_angle(const mpu6050_accel_g_t *accel) {
    if (!accel) return 0.0f;
    
    // Calculate tilt angle using Y and Z axes (assuming sensor oriented vertically)
    float angle_rad = atan2(accel->y, accel->z);
    float angle_deg = angle_rad * (180.0f / M_PI);
    
    return angle_deg;
}

float water_level_angle_to_height(float angle) {
    if (!current_water_level.is_calibrated) return 0.0f;
    
    // Calculate relative angle from calibration point
    float relative_angle = angle - calibration_angle;
    
    // Convert angle to height (adjust this formula based on your mechanical setup)
    // Assuming 90 degrees of rotation corresponds to 50cm of height
    float height = (relative_angle / 90.0f) * WATER_TANK_MAX_HEIGHT_CM;
    
    // Clamp to valid range
    if (height < 0.0f) height = 0.0f;
    if (height > WATER_TANK_MAX_HEIGHT_CM) height = WATER_TANK_MAX_HEIGHT_CM;
    
    return height;
}

float water_level_height_to_volume(float height_cm) {
    // Linear relationship: 50cm = 20L
    float volume = (height_cm / WATER_TANK_MAX_HEIGHT_CM) * WATER_TANK_MAX_VOLUME_L;
    
    if (volume < 0.0f) volume = 0.0f;
    if (volume > WATER_TANK_MAX_VOLUME_L) volume = WATER_TANK_MAX_VOLUME_L;
    
    return volume;
}

float water_level_height_to_percentage(float height_cm) {
    float percentage = (height_cm / WATER_TANK_MAX_HEIGHT_CM) * 100.0f;
    
    if (percentage < 0.0f) percentage = 0.0f;
    if (percentage > 100.0f) percentage = 100.0f;
    
    return percentage;
}