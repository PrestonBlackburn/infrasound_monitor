#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
//    SUB_STATE,
    SUB_SENSOR,
    SUB_MIC,
    SUB_WEBSERVER,
//    SUB_WIFI,
    SUB_LORA,
    SUB_DISPLAY,
    SUB_EXPANDER,
    SUB_BATTERY,
    SUB_COUNT
} subsystem_t;

typedef enum {
    SS_INIT,
    SS_OK,
    SS_WAITING,
    SS_FAILED,
    SS_FATAL
} subsystem_state_t;

typedef enum {
    PAT_SOLID,
    PAT_BLINK,
    PAT_CODE
} led_pat_kind_t;

typedef struct {
    uint8_t        leds; // LED_* bitmask
    led_pat_kind_t kind;
    uint8_t        count; // for PAT_CODE: blinks per cycle
} led_pattern_t;

// LED bit mask
#define LED_RED    (1u << 0) // Bit 0 (Binary: 0000 0001, Value: 1)
#define LED_YELLOW (1u << 1) // Bit 1 (Binary: 0000 0010, Value: 2)
#define LED_GREEN  (1u << 2) // Bit 2 (Binary: 0000 0100, Value: 4)

void                status_set(subsystem_t s, subsystem_state_t st);
subsystem_state_t   status_get(subsystem_t s);
void                status_lora_activity(void);               // call after each uplink
led_pattern_t       status_compute(int64_t now_us);
led_pattern_t       status_current(void);
void                status_override(led_pattern_t p);         // for future test fixtures
void                status_override_clear(void);
void                status_dump(void);                        // log every subsystem state
const char         *status_sub_name(subsystem_t s);
const char         *status_state_name(subsystem_state_t st);


#ifdef __cplusplus
}
#endif