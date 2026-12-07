// infrasound_monitor.c

#include <stdio.h>
#include "esp_netif.h"
#include "wifi.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_heap_caps.h"

#include "pressure_sensor.h"
#include "display.h"
#include "state.h"
#include "webserver.h"
#include "battery.h"
#include "lorawan.h"
#include "i2s_mic.h"
#include "expander.h"
#include "status.h"

// feature flags for tasks
#define SENSOR           0
#define MIC              0
#define EXPANDER         1
#define DISPLAY          0
#define BATTERY          0
#define LORA             1
#define WEBSERVER        1
#define VERBOSE          1
// also see CMakeLists for lora

static void log_heap(const char *where) {
    ESP_LOGI("heap", "%s: internal free=%u, largest block=%u, min ever=%u", where,
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
             (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL),
             (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL));
}

void app_main(void)
{
    printf("Booting Up Monitor!\n");
    log_heap("boot");

    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // init shared mutex and state_t
    state_init();
    log_heap("after init");


    #if BATTERY
        log_heap("start battery");
        ESP_ERROR_CHECK(battery_start());
        log_heap("after battery");
    #else
        log_heap("skip battery");
        status_set(SUB_BATTERY, SS_OK);
    #endif


    #if SENSOR
        log_heap("start diff pressure sensor");
        ESP_ERROR_CHECK(sensor_start());
        log_heap("after diff pressure sensor");
    #else
        log_heap("skipping diff pressure sensor");
        status_set(SUB_SENSOR, SS_OK);
    #endif


    #if MIC
        log_heap("start mic");
        ESP_ERROR_CHECK(i2s_start());
        log_heap("after mic");
    #else
        log_heap("skipping mic");
        status_set(SUB_MIC, SS_OK);
    #endif


    #if EXPANDER
        log_heap("start expander");
        ESP_ERROR_CHECK(expander_start());
        log_heap("after expander");
    #else
        log_heap("skipping expander");
        status_set(SUB_EXPANDER, SS_OK);
    #endif


    #if DISPLAY
        log_heap("start display");
        ESP_ERROR_CHECK(display_start());
        log_heap("after display");
    #else
        log_heap("skip display");
        status_set(SUB_DISPLAY, SS_OK);
    #endif
    

    #if LORA
        log_heap("start lorawan");
        ESP_ERROR_CHECK(lorawan_radio_init());   // shared SPI + SX1262 up, idle
        ESP_ERROR_CHECK(start_lorawan_task());
        log_heap("after lorawan");
    #else
        log_heap("skip lorawan");
        status_set(SUB_LORA, SS_OK);
    #endif

    
    #if WEBSERVER
        log_heap("start webserver");
        ESP_ERROR_CHECK(webserver_start());
        log_heap("after webserver");

        log_heap("start wifi");
        ESP_ERROR_CHECK(wifi_init_sta());
        log_heap("after wifi");
    #else
        log_heap("skip webserver");
        status_set(SUB_WEBSERVER, SS_OK);
    #endif


    #if VERBOSE
        sensor_set_verbose(true);  //override logging setting
    #endif

}
