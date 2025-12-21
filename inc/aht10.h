#ifndef __AHT10_H__
#define __AHT10_H__

#include <stdint.h>
#include <stdbool.h>
#include "hardware/i2c.h"

#ifdef __cplusplus
extern "C" {
#endif

// AHT10 I2C Configuration
#define AHT10_I2C_PORT          i2c0        // Usando i2c0 para não conflitar com SSD1306
#define AHT10_I2C_ADDR          0x38        // Endereço padrão AHT10
#define AHT10_I2C_SDA           0           // GPIO 0 (fio azul escuro)
#define AHT10_I2C_SCL           2           // GPIO 2 (fio amarelo)
#define AHT10_I2C_SPEED         400000      // 400kHz

// AHT10 Commands
#define AHT10_CMD_INIT          0xE1        // Initialization command
#define AHT10_CMD_TRIGGER       0xAC        // Trigger measurement
#define AHT10_CMD_SOFT_RESET    0xBA        // Soft reset
#define AHT10_STATUS_BUSY       0x80        // Status busy bit
#define AHT10_STATUS_CALIBRATED 0x08        // Calibration bit

// Environmental Control Thresholds
#define TEMP_THRESHOLD_HIGH     35.0f       // °C - Liga ventilador
#define TEMP_TARGET             30.0f       // °C - Temperatura alvo
#define TEMP_HYSTERESIS         2.0f        // °C - Histerese
#define HUMIDITY_MIN            40.0f       // % - Umidade mínima
#define HUMIDITY_MAX            70.0f       // % - Umidade máxima

// Data Structures
typedef struct {
    float temperature_c;
    float humidity_percent;
    bool is_valid;
    uint32_t timestamp_ms;
} aht10_reading_t;

typedef struct {
    bool fan_enabled;
    bool temp_alarm;
    bool humidity_alarm;
    float temp_setpoint;
    uint32_t fan_runtime_ms;
} environmental_control_t;

// Function Declarations
bool aht10_init(void);
bool aht10_soft_reset(void);
bool aht10_trigger_measurement(void);
bool aht10_read_data(aht10_reading_t *reading);
bool aht10_is_busy(void);

// Environmental Control Functions
bool environmental_control_init(void);
void environmental_control_update(const aht10_reading_t *reading);
environmental_control_t environmental_get_status(void);
void environmental_set_fan(bool enable);

// Utility Functions
float aht10_raw_to_temperature(uint32_t raw);
float aht10_raw_to_humidity(uint32_t raw);
bool aht10_validate_reading(const aht10_reading_t *reading);

#ifdef __cplusplus
}
#endif

#endif // __AHT10_H__