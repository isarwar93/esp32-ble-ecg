#ifndef CONFIG_H
#define CONFIG_H

#include "esp_adc/adc_oneshot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "freertos/semphr.h"

#include "esp_system.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_bt.h"
#include "esp_gap_ble_api.h"
#include "esp_gatts_api.h"
#include "esp_bt_defs.h"
#include "esp_bt_main.h"
#include "esp_bt_device.h"
#include "esp_gatt_common_api.h"
#include "esp_timer.h"
#include "sdkconfig.h"


#define CONFIG_EXAMPLE_GATTS_NOTIFY_THROUGHPUT 1
#define CONFIG_EXAMPLE_GATTC_WRITE_THROUGHPUT 1

#define GATTS_TAG "GATTS_DEMO"


extern adc_oneshot_unit_handle_t adc_handle;


#endif