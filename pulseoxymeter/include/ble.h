#ifndef BLE_H
#define BLE_H

#include "nimble.hpp"
#include "utils.h"

//All following services uuids are in hex

#define GATT_HRS_SERVICE_UUID                   "180d"
#define GATT_HRS_MEASURE_CHAR_UUID              "2a37"
#define GATT_HRS_BODY_SENSOR_LOC_CHAR_UUID      "2a38"

#define GATT_POX_SERVICE_UUID                    "1822"
#define GATT_POX_CONT_MEAS_UUID                  "2a5F"    // Notify
#define GATT_POX_FEATURE_UUID                    "2a60"    // Read

#define GATT_DEVICE_INFO_SERVICE_UUID           "180a"
#define GATT_MANUFACTURER_NAME_CHAR_UUID        "2a29"
#define GATT_MODEL_NUMBER_CHAR_UUID             "2a24"

#define GATT_BATTERY_SERVICE_UUID               "180f"
#define GATT_BATTERY_LEVEL_CHAR_UUID            "2a19"

#define GATT_CUSTOM_ENCRYPTED_SERVICE_UUID  "dead"
#define GATT_CUSTOM_ENCRYPTED_CHAR_UUID     "beef"

#define GATT_CUSTOM_SERVICE_UUID            "baad"
#define GATT_CUSTOM_CHAR_UUID               "f00d"
#define GATT_CUSTOM_DESCRIPTOR_UUID         "c01d"


enum BodySensorLocation : uint8_t {
    LOCATION_OTHER        = 0,
    LOCATION_CHEST        = 1,
    LOCATION_WRIST        = 2,
    LOCATION_FINGER       = 3,
    LOCATION_HAND         = 4,
    LOCATION_EAR_LOBE     = 5,
    LOCATION_FOOT         = 6
};

class BLE{
public:
    ServerCallbacks serverCallbacks;
    CharacteristicCallbacks chrCallbacks;
    DescriptorCallbacks dscCallbacks;

    NimBLECharacteristic* hrChracteristics;

    uint16_t encode_sfloat_11073(float v);
    std::string buildPlxContinuous(float spo2Pct, float pulseBpm);
    size_t build_plx_continuous(float spo2_percent, float pulse_bpm, uint8_t out[6]);
    NimBLECharacteristic* poxChracteristics;

    NimBLECharacteristic* batteryChracteristics;

    void init();
    void dataSend(bool pulseData,float* data);

private:

    NimBLEService* setupHeartRateService();
    NimBLEService* setupPoxService();
    NimBLEService* setupBatteryService();
    NimBLEService* setupDeviceInfoService();
    NimBLEService* setupEncryptedCustomService();
    NimBLEService* setupCustomService();

    uint8_t heartRate = 0;
    uint8_t batteryLevel = 100;

    NimBLEServer* pServer;

    uint8_t data[NUM_DATA_POINTS*10];
    bool dataReady = false;
    int countRow = 0;
    int countBuffer = 0;
    int dataRead = 0;

    // Timer variables
    unsigned long lastTime = 0;
    unsigned long timerDelay = 3;

    //TODO: For deep sleep
    int pinShutdown = 14;
    int sleepPin = 12;

    bool deviceConnected = false;
    bool goSleep = false;
    // // create variable to save the millis of the last time the data was sent
    unsigned long lastTimeDataSent = 0;
};
#endif //BLE_H