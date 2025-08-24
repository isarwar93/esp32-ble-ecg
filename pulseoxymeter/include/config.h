#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>

#if CONFIG_FREERTOS_UNICORE
  #define CORE_A 0
  #define CORE_B 0
#else
  #define CORE_A 0   // Producer
  #define CORE_B 1   // Consumer
#endif

#define BLE_DEVICE_NAME "Heart Monitor"
#define bufferLength 5
#define bufferCount 2

#define POX_I2C_SDA 17
#define POX_I2C_SCL 18

#define BATTERY_ADC_PIN 32 // ADC1_CHANNEL_4
#define ADC_INPUT ADC1_CHANNEL_4 // pin 32


#define NUM_DATA_POINTS 5
extern float globalFloatData[];


#endif