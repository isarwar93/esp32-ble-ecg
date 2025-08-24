#include "config.h"
#include "pulseOximeter.h"
#include "esp_adc_cal.h"
#include "ble.h"

PulseOximeter pox_sensor;
BLE ble;

// Queue to pass data between cores
static QueueHandle_t sampleQ;

// static float latestData[NUM_DATA_POINTS];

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
        // Wait up to 100 ms for a sample
        if (xQueueReceive(sampleQ, currentData, pdMS_TO_TICKS(100)) == pdTRUE) {
            // Serial.println("Accessing queue");
            // Serial.printf("val = %0.2f,%0.2f,%0.2f,%0.2f\n",
            //                 currentData[0], currentData[1],
            //                 currentData[2], currentData[3]);
            ble.loop(currentData);
        } else {
            // Timeout: yield a bit
            vTaskDelay(pdMS_TO_TICKS(1));
        }
    }
}

void setup(void) {
    Serial.begin(115200);
    while(!Serial){delay(2000);}
    pox_sensor.init();
    ble.init();

    // setting adc to read from pin 32 with 12 bits of resolution
    adc1_config_width((adc_bits_width_t)ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(ADC_INPUT, ADC_ATTEN_DB_12);
    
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
    // delay(1);
    // uint16_t hrVal = analogRead(32);
    // Serial.println(hrVal);
    
    vTaskDelay(pdMS_TO_TICKS(1000));
}
