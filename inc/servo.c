#include "servo.h"
#include "pico/stdlib.h"
#include <stdio.h>
#include <string.h>

// Static variables for servo control
static bool servo_initialized = false;
static servo_control_t servo_control = {0};
static uint slice_num;
static uint channel;

// Servo Core Functions
bool servo_init(void) {
    if (servo_initialized) return true;
    
    // Configure GPIO for PWM
    gpio_set_function(SERVO_PIN, GPIO_FUNC_PWM);
    
    // Get PWM slice and channel
    slice_num = pwm_gpio_to_slice_num(SERVO_PIN);
    channel = pwm_gpio_to_channel(SERVO_PIN);
    
    // Configure PWM for 50Hz (20ms period)
    // Clock = 125MHz, divider = 125 -> 1MHz
    // Top = 20000 -> 20ms period (50Hz)
    pwm_set_clkdiv(slice_num, 125.0f);
    pwm_set_wrap(slice_num, 19999); // 20000 - 1
    
    // Start with servo in closed position
    servo_set_angle(FEED_POSITION_CLOSED);
    pwm_set_enabled(slice_num, true);
    
    servo_initialized = true;
    printf("Servo motor inicializado no GPIO %d\n", SERVO_PIN);
    
    return true;
}

bool servo_set_angle(uint8_t angle) {
    if (!servo_initialized || angle > 180) return false;
    
    uint16_t pulse_width = servo_angle_to_pulse(angle);
    pwm_set_chan_level(slice_num, channel, pulse_width);
    
    servo_control.current_angle = angle;
    return true;
}

bool servo_move_to_position(uint8_t position) {
    if (position > 180) return false;
    
    servo_control.target_angle = position;
    return servo_set_angle(position);
}

void servo_feed_fish(void) {
    printf("🐠 ALIMENTAÇÃO INICIADA!\n");
    
    // Abrir alimentador
    servo_control.state = SERVO_STATE_OPENING;
    servo_move_to_position(FEED_POSITION_OPEN);
    sleep_ms(1000); // Aguardar movimento
    
    // Manter aberto por tempo determinado
    servo_control.state = SERVO_STATE_OPEN;
    printf("🐠 Dispensando ração por %dms...\n", FEED_DURATION_MS);
    sleep_ms(FEED_DURATION_MS);
    
    // Fechar alimentador
    servo_control.state = SERVO_STATE_CLOSING;
    servo_move_to_position(FEED_POSITION_CLOSED);
    sleep_ms(1000); // Aguardar fechamento
    
    servo_control.state = SERVO_STATE_CLOSED;
    servo_control.last_feed_time = to_ms_since_boot(get_absolute_time());
    servo_control.feed_count++;
    
    printf("🐠 ALIMENTAÇÃO CONCLUÍDA! Total: %lu alimentações\n", servo_control.feed_count);
}

void servo_set_auto_feed(bool enabled, uint32_t interval_hours) {
    servo_control.auto_feed_enabled = enabled;
    servo_control.feed_interval_hours = interval_hours;
    
    printf("Alimentação automática: %s (intervalo: %lu horas)\n", 
           enabled ? "ATIVADA" : "DESATIVADA", interval_hours);
}

// Feed Control Functions
bool feed_control_init(void) {
    if (!servo_init()) {
        return false;
    }
    
    memset(&servo_control, 0, sizeof(servo_control));
    servo_control.state = SERVO_STATE_CLOSED;
    servo_control.current_angle = FEED_POSITION_CLOSED;
    servo_control.target_angle = FEED_POSITION_CLOSED;
    servo_control.auto_feed_enabled = true;
    servo_control.feed_interval_hours = 8; // Alimentar a cada 8 horas por padrão
    
    printf("Sistema de alimentação inicializado\n");
    printf("Intervalo padrão: %lu horas\n", servo_control.feed_interval_hours);
    
    return true;
}

void feed_control_update(void) {
    if (!servo_control.auto_feed_enabled) return;
    
    if (feed_is_time_to_feed()) {
        servo_feed_fish();
    }
}

servo_control_t feed_get_status(void) {
    return servo_control;
}

void feed_manual_trigger(void) {
    printf("🐠 ALIMENTAÇÃO MANUAL ACIONADA!\n");
    servo_feed_fish();
}

bool feed_is_time_to_feed(void) {
    if (!servo_control.auto_feed_enabled) return false;
    
    uint32_t current_time = to_ms_since_boot(get_absolute_time());
    uint32_t interval_ms = servo_control.feed_interval_hours * 60 * 60 * 1000;
    
    // Primeira alimentação ou tempo decorrido
    if (servo_control.last_feed_time == 0 || 
        (current_time - servo_control.last_feed_time) >= interval_ms) {
        return true;
    }
    
    return false;
}

// Utility Functions
uint16_t servo_angle_to_pulse(uint8_t angle) {
    // Mapear ângulo (0-180°) para largura de pulso (1000-2000µs)
    // Em termos de contagem PWM: 1000-2000 counts para 1-2ms
    return SERVO_MIN_PULSE + ((angle * (SERVO_MAX_PULSE - SERVO_MIN_PULSE)) / 180);
}

uint8_t servo_pulse_to_angle(uint16_t pulse) {
    if (pulse < SERVO_MIN_PULSE) pulse = SERVO_MIN_PULSE;
    if (pulse > SERVO_MAX_PULSE) pulse = SERVO_MAX_PULSE;
    
    return ((pulse - SERVO_MIN_PULSE) * 180) / (SERVO_MAX_PULSE - SERVO_MIN_PULSE);
}