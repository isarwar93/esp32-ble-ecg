#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include <math.h>
#include "driver/adc.h"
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


// Choose your board's ADC resolution
#define  ADC_BITS    12      
#define  ADC_MAX     (1L << ADC_BITS) - 1

#define ECG_ADC_PIN         GPIO_NUM_32    // GPIO32
#define PULSE_RATE_ADC_PIN  GPIO_NUM_33    // GPIO33
#define TEMPERATURE_ADC_PIN        GPIO_NUM_34    // GPIO33
#define BATTERY_ADC_PIN     GPIO_NUM_35    // GPIO39


#define NUM_DATA_POINTS 5
extern float globalFloatData[];


// ====== Constants for temperature sensor  ======
// static const long  Rseries     = 4400;   // series resistor in ohms (e.g. 10k)
#define   NTC_DIVIDER_RESISTOR     4150   // series resistor in ohms (e.g. 10k)
#define   NTC_NOMINAL_RESISTANCE   10000   // NTC nominal resistance at T0 (usually 10k)
#define   NOMINAL_TEMPERATURE_KELVIN 273.15f + 25.0f // nominal temperature in Kelvin
#define   NTC_BETA  3745.81f        // typical for many 10k NTCs (check your datasheet)
// simple oversampling for a steadier reading
#define   NTC_NUM_SAMPLES 40

#endif