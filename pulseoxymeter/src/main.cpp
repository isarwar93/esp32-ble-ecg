#include "config.h"
#include "pulseOximeter.h"
#include "esp_adc_cal.h"
#include "ble.h"

PulseOximeter pox_sensor;
BLE ble;

// Queue to pass data between cores
static QueueHandle_t sampleQ;

// Helper: non-blocking send that drops oldest if full
inline BaseType_t xQueueSendDropOldest(QueueHandle_t q, const void* item) {
  // First try a non-blocking send
  if (xQueueSend(q, item, 0) == pdTRUE) return pdTRUE;

  // Full: remove the oldest and try again
  float trash[NUM_DATA_POINTS]; // or uint8_t[20], etc. matching item size
  (void)xQueueReceive(q, trash, 0);   // guaranteed to succeed if it was full
  return xQueueSend(q, item, 0);       // should succeed now
}

// Producer task: Sensor reading and pushes to queue
void sensorTask(void *arg) {
    Serial.println("Sensor task created");
    // const TickType_t period = pdMS_TO_TICKS(20); // 50 Hz
    const TickType_t period = pdMS_TO_TICKS(1); //  20Hz
    TickType_t last = xTaskGetTickCount();
    float currentData[NUM_DATA_POINTS];
    while (true) {
        vTaskDelayUntil(&last, period);
        
        while (!pox_sensor.read_pox(currentData)){
            vTaskDelay(1);
        }
        // Non-blocking send; oldest drop if queue full
        (void)xQueueSendDropOldest(sampleQ, currentData);
    }
}

// Consumer task: receives from queue and send over ble
void bleTask(void *arg) {
    vTaskDelay(pdMS_TO_TICKS(1000));
    Serial.println("ble task created");
    float currentData[NUM_DATA_POINTS];
    while (true) {
        // Wait up to 1 ms for a sample
        if (xQueueReceive(sampleQ, currentData, pdMS_TO_TICKS(1)) == pdTRUE) {
            ble.dataSend(true,currentData);
        } else {
            // Timeout: yield a bit
            // no pulse oximeter data received, send pulse rate data
            // make the logic better
            ble.dataSend(false,currentData);
            vTaskDelay(pdMS_TO_TICKS(1));
            // slow it down for now, needs to remove it
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }
}

void setup(void) {
    Serial.begin(115200);
    while(!Serial){delay(2000);}

    pox_sensor.init();
    ble.init();

    // // setting adc to read from pin 32 with 12 bits of resolution
    // adc1_config_width((adc_bits_width_t)ADC_WIDTH_BIT_12);
    // adc1_config_channel_atten(ADC_INPUT, ADC_ATTEN_DB_12);
    
    Serial.printf("Boot on core %u\n", xPortGetCoreID());

    uint8_t queueMultiplierSize = 10;
    // Create queue for NUM samples
    sampleQ = xQueueCreate(queueMultiplierSize, sizeof(float)*NUM_DATA_POINTS);
    
    if (!sampleQ) {
        Serial.println("Failed to create RTOS primitives");
        while (true) { delay(1000); }
    }

    // Create the producer pinned to CORE_A
    xTaskCreatePinnedToCore(
        sensorTask,
        "sensor",
        4096,          // stack size in words (approx bytes on ESP32/xtensa)
        nullptr,
        3,             // priority (higher than idle)
        nullptr,
        CORE_A
    );

    // Create the consumer pinned to CORE_B
    xTaskCreatePinnedToCore(
        bleTask,
        "ble",
        4096,
        nullptr,
        2,
        nullptr,
        CORE_B
    );
}

void loop() {
   vTaskDelay(pdMS_TO_TICKS(10));
}