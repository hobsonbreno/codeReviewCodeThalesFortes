#ifndef __SERVO_H__
#define __SERVO_H__

#include <stdint.h>
#include <stdbool.h>
#include "hardware/pwm.h"
#include "hardware/gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

// Servo Configuration
#define SERVO_PIN           16          // GPIO 16 para servo motor
#define SERVO_PWM_FREQ      50          // 50Hz (período de 20ms)
#define SERVO_MIN_PULSE     1000        // 1ms (0 graus)
#define SERVO_MAX_PULSE     2000        // 2ms (180 graus)
#define SERVO_CENTER_PULSE  1500        // 1.5ms (90 graus)

// Feed Control Parameters
#define FEED_POSITION_CLOSED    0       // Posição fechada (0°)
#define FEED_POSITION_OPEN      90      // Posição aberta (90°)
#define FEED_POSITION_FULL      180     // Posição totalmente aberta (180°)
#define FEED_DURATION_MS        3000    // Tempo de alimentação (3 segundos)

// Data Structures
typedef enum {
    SERVO_STATE_CLOSED = 0,
    SERVO_STATE_OPENING,
    SERVO_STATE_OPEN,
    SERVO_STATE_CLOSING
} servo_state_t;

typedef struct {
    servo_state_t state;
    uint8_t current_angle;
    uint8_t target_angle;
    uint32_t last_feed_time;
    uint32_t feed_count;
    bool auto_feed_enabled;
    uint32_t feed_interval_hours;
} servo_control_t;

// Function Declarations
bool servo_init(void);
bool servo_set_angle(uint8_t angle);
bool servo_move_to_position(uint8_t position);
void servo_feed_fish(void);
void servo_set_auto_feed(bool enabled, uint32_t interval_hours);

// Feed Control Functions
bool feed_control_init(void);
void feed_control_update(void);
servo_control_t feed_get_status(void);
void feed_manual_trigger(void);
bool feed_is_time_to_feed(void);

// Utility Functions
uint16_t servo_angle_to_pulse(uint8_t angle);
uint8_t servo_pulse_to_angle(uint16_t pulse);

#ifdef __cplusplus
}
#endif

#endif // __SERVO_H__