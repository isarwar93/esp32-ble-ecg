#include "pulseOximeter.h"
#include "esp_adc_cal.h"
#include "ble.h"


PulseOximeter pox_sensor;
BLE ble;

void setup(void) {
    Serial.begin(115200);
    while(!Serial){delay(2000);}
    pox_sensor.init();
    ble.init();

    // setting adc to read from pin 32 with 12 bits of resolution
    adc1_config_width((adc_bits_width_t)ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(ADC_INPUT, ADC_ATTEN_DB_12);

}

void loop() {
    delay(1);
    // uint16_t hrVal = analogRead(32);
    // Serial.println(hrVal);
    pox_sensor.loop();
    ble.loop();
}