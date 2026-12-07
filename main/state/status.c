#include <stdatomic.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "status.h"

static const char *TAG = "status";   

static _Atomic uint8_t subsys_state[SUB_COUNT]; // zero = SS_INIT, start all in init
static _Atomic int64_t subsys_lora_activity_us;
static _Atomic uint32_t subsys_override; // bit 31 = active, then count<<16 | kind<<8 | leds

static const char *SUB_NAMES[SUB_COUNT]  = { 
    "sensor", 
    "mic", 
    "webserver", 
//    "wifi", 
    "lora",
    "display",
    "battery",
    "expander"
};

static const char *STATE_NAMES[] = { 
    "init", 
    "ok", 
    "waiting", 
    "failed", 
    "fatal" 
};

const char *status_sub_name(subsystem_t s) {
    return SUB_NAMES[s];
}

const char *status_state_name(subsystem_state_t st) {
    return STATE_NAMES[st];
}

void status_set(subsystem_t s, subsystem_state_t st) {
    if (atomic_exchange(&subsys_state[s], st) != st) {
        ESP_LOGI(TAG, "%s -> %s", SUB_NAMES[s], STATE_NAMES[st]);
    }
}

subsystem_state_t status_get(subsystem_t s) {
    return (subsystem_state_t)atomic_load(&subsys_state[s]);
}

void status_lora_activity(void) {
    atomic_store(&subsys_lora_activity_us, esp_timer_get_time());
}

void status_override(led_pattern_t p) {
    atomic_store(&subsys_override, (1u << 31) | ((uint32_t)p.count << 16) |
                ((uint32_t)p.kind << 8) | p.leds);
}

void status_override_clear(void) {
    atomic_store(&subsys_override, 0);
}

// set statuses and return LED state
led_pattern_t status_compute(int64_t now_us) {
    bool booting = false;
    bool waiting = false;
    int first_failed = -1;

    for (int i = 0; i < SUB_COUNT; i++) {
        switch (atomic_load(&subsys_state[i])) {
            case SS_FATAL: 
                return (led_pattern_t) {LED_RED, PAT_SOLID, 0};
            case SS_FAILED:
                if (first_failed < 0) {
                    first_failed = i;
                }
                break;
            case SS_INIT: 
                booting = true; 
                break;
            case SS_WAITING:
                waiting = true;
                break;
            default:
                break;
        }
    }

        if (first_failed >= 0) {
            return (led_pattern_t){LED_RED, PAT_CODE, (uint8_t)(first_failed + 1)};
        }
        if (booting) {
            return (led_pattern_t){LED_YELLOW, PAT_SOLID, 0};
        }
        if (waiting) {
            return (led_pattern_t){LED_YELLOW, PAT_BLINK, 0};
        }

        int64_t last = atomic_load(&subsys_lora_activity_us);
        bool sending = last && (now_us - last) < 1000000;
        return (led_pattern_t){LED_GREEN, sending ? PAT_BLINK : PAT_SOLID, 0};
}

led_pattern_t status_current(void) {
    uint32_t o = atomic_load(&subsys_override);
    if (o & (1u << 31)) {
        return (led_pattern_t) {
            (uint8_t)(o & 0xFF), 
            (led_pat_kind_t)((o >> 8) & 0xFF),
            (uint8_t)((o >> 16) & 0xFF)
        };
    }
    return status_compute(esp_timer_get_time());
}

void status_dump(void) {
    for (int i = 0; i < SUB_COUNT; i++) {
        ESP_LOGI(TAG, "%-10s %s", SUB_NAMES[i], STATE_NAMES[atomic_load(&subsys_state[i])]);
    }
}