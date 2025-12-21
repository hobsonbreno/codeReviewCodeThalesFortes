#ifndef __MPU6050_H__
#define __MPU6050_H__

#include <stdint.h>
#include <stdbool.h>
#include "hardware/i2c.h"

#ifdef __cplusplus
extern "C" {
#endif

// MPU-6050 I2C Configuration
#define MPU6050_I2C_PORT        i2c1        // Mudando para i2c1 (AHT10 usa i2c0)
#define MPU6050_I2C_ADDR        0x68        // Endereço padrão MPU-6050
#define MPU6050_I2C_SDA         14          // GPIO 14 (compatível com SSD1306)
#define MPU6050_I2C_SCL         15          // GPIO 15 (compatível com SSD1306)
#define MPU6050_I2C_SPEED       400000      // 400kHz

// MPU-6050 Register Addresses
#define MPU6050_PWR_MGMT_1      0x6B
#define MPU6050_SMPLRT_DIV      0x19
#define MPU6050_CONFIG          0x1A
#define MPU6050_GYRO_CONFIG     0x1B
#define MPU6050_ACCEL_CONFIG    0x1C
#define MPU6050_ACCEL_XOUT_H    0x3B
#define MPU6050_ACCEL_YOUT_H    0x3D
#define MPU6050_ACCEL_ZOUT_H    0x3F
#define MPU6050_WHO_AM_I        0x75

// Water Level System Configuration
#define WATER_TANK_MAX_HEIGHT_CM    50      // Altura máxima: 50cm
#define WATER_TANK_MAX_VOLUME_L     20      // Volume máximo: 20 litros
#define WATER_LEVEL_SAMPLES         10      // Amostras para média móvel
#define CALIBRATION_SAMPLES         100     // Amostras para calibração

// Data Structures
typedef struct {
    int16_t x;
    int16_t y;
    int16_t z;
} mpu6050_accel_raw_t;

typedef struct {
    float x;
    float y;
    float z;
} mpu6050_accel_g_t;

typedef struct {
    float height_cm;
    float volume_liters;
    float percentage;
    bool is_calibrated;
    float zero_position_angle;
} water_level_t;

// Function Declarations
bool mpu6050_init(void);
bool mpu6050_test_connection(void);
bool mpu6050_read_accel_raw(mpu6050_accel_raw_t *accel);
bool mpu6050_read_accel_g(mpu6050_accel_g_t *accel);

// Water Level Functions
bool water_level_init(void);
bool water_level_calibrate_zero(void);
water_level_t water_level_read(void);
float water_level_get_angle(void);
void water_level_reset_calibration(void);

// Utility Functions
float mpu6050_calculate_tilt_angle(const mpu6050_accel_g_t *accel);
float water_level_angle_to_height(float angle);
float water_level_height_to_volume(float height_cm);
float water_level_height_to_percentage(float height_cm);

#ifdef __cplusplus
}
#endif

#endif // __MPU6050_H__