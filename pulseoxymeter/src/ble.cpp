/**
 * @brief Heart Rate Measurement Characteristic Flags (BLE Specification)
 *
 * The following flag bits are used in the Heart Rate Measurement characteristic to indicate
 * the format and presence of additional data fields as defined by the Bluetooth SIG Heart Rate Service specification.
 *
 * Bit layout (8 bits):
 *  - Bit 0 (0x01): Heart Rate Value Format
 *      - 0: Heart Rate Value Format is UINT8
 *      - 1: Heart Rate Value Format is UINT16
 *  - Bit 1 (0x02): Sensor Contact Status
 *      - 0: Sensor Contact feature not supported in this packet
 *      - 1: Sensor Contact feature supported in this packet
 *  - Bit 2 (0x04): Sensor Contact Detected
 *      - 0: Sensor Contact not detected
 *      - 1: Sensor Contact detected
 *  - Bit 3 (0x08): Energy Expended Status
 *      - 0: Energy Expended field not present
 *      - 1: Energy Expended field present
 *  - Bit 4 (0x10): RR-Interval
 *      - 0: RR-Interval values not present
 *      - 1: One or more RR-Interval values are present
 *  - Bits 5-7: Reserved for future use
 *
 * Example usage:
 *   - 0b00000000: 8-bit heart rate value, no extra information
 *   - 0b00000001: 16-bit heart rate value, no extra information
 *   - 0b00000110: Sensor contact supported and detected
 *   - 0b00001000: Energy Expended field present
 *   - 0b00010000: RR-Interval values present
 *
 * Reference: Bluetooth SIG Heart Rate Service Specification
 */
#include "ble.h"
/**
 *  NimBLE_Server Demo:
 *
 *  Demonstrates many of the available features of the NimBLE server library.
 *
 *  Created: on March 22 2020
 *      Author: H2zero
 */


void BLE::init(){

    /** Initialize NimBLE and set the device name */
    NimBLEDevice::init(BLE_DEVICE_NAME);

    /**
     * Set the IO capabilities of the device, each option will trigger a different pairing method.
     *  BLE_HS_IO_DISPLAY_ONLY    - Passkey pairing
     *  BLE_HS_IO_DISPLAY_YESNO   - Numeric comparison pairing
     *  BLE_HS_IO_NO_INPUT_OUTPUT - DEFAULT setting - just works pairing
     */
    // NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY); // use passkey
    // NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_YESNO); //use numeric comparison

    /**
     *  2 different ways to set security - both calls achieve the same result.
     *  no bonding, no man in the middle protection, BLE secure connections.
     *
     *  These are the default values, only shown here for demonstration.
     */
    // NimBLEDevice::setSecurityAuth(false, false, true);

    NimBLEDevice::setSecurityAuth(
        /*BLE_SM_PAIR_AUTHREQ_BOND | 
        BLE_SM_PAIR_AUTHREQ_MITM |*/ 
        BLE_SM_PAIR_AUTHREQ_SC);

    pServer = NimBLEDevice::createServer();
    pServer->setCallbacks(&serverCallbacks);
    NimBLEService* healthService = setupHeartRateService();
    NimBLEService* pBatteryService = setupBatteryService();
    NimBLEService* pDeviceInfoService = setupDeviceInfoService();

    NimBLEService* pEncryptedService = setupEncryptedCustomService();
    NimBLEService* pCustomService = setupCustomService();


    /** Create an advertising instance and add the services to the advertised data */
    NimBLEAdvertising* pAdvertising = NimBLEDevice::getAdvertising();
    pAdvertising->setName((String(BLE_DEVICE_NAME) + "Adv").c_str());

    pAdvertising->addServiceUUID(healthService->getUUID());
    pAdvertising->addServiceUUID(pBatteryService->getUUID());
    pAdvertising->addServiceUUID(pDeviceInfoService->getUUID());
    pAdvertising->addServiceUUID(pEncryptedService->getUUID());
    pAdvertising->addServiceUUID(pCustomService->getUUID());


    /*
     *  If the device is battery powered you may consider setting scan response
     *  to false as it will extend battery life at the expense of less data sent.
     */
    pAdvertising->enableScanResponse(true);
    pAdvertising->start();
    Serial.printf("BLE Advertising Started\n");
}

NimBLEService* BLE::setupHeartRateService() {
    NimBLEService* healthService = pServer->createService(GATT_HRS_SERVICE_UUID);
    hrChracteristics =
    healthService->createCharacteristic(GATT_HRS_MEASURE_CHAR_UUID, 
                    NIMBLE_PROPERTY::READ | 
                    NIMBLE_PROPERTY::WRITE | 
                    NIMBLE_PROPERTY::NOTIFY);
    hrChracteristics->setValue("HR Data");
    hrChracteristics->setCallbacks(&chrCallbacks);

    BodySensorLocation location = LOCATION_WRIST;
    healthService->createCharacteristic(
        GATT_HRS_BODY_SENSOR_LOC_CHAR_UUID,
        NIMBLE_PROPERTY::READ
    )->setValue(reinterpret_cast<uint8_t*>(&location), 1);
    healthService->start();
    return healthService;
}

NimBLEService* BLE::setupBatteryService() {
    NimBLEService* batService = pServer->createService(GATT_BATTERY_SERVICE_UUID);
    batteryChracteristics = batService->createCharacteristic(
        GATT_BATTERY_LEVEL_CHAR_UUID,
        NIMBLE_PROPERTY::READ
    );


    //dynamically respond to read
    class BatteryReadCallback : public NimBLECharacteristicCallbacks {
        void onRead(NimBLECharacteristic* pChar,NimBLEConnInfo& connInfo) override {
            uint8_t batteryLevel = analogRead(BATTERY_ADC_PIN)/16; // your function or simulated value
            pChar->setValue(&batteryLevel, 1);
            Serial.printf("Battery read requested, responding with: %d%%\n", batteryLevel);
        }
    };

    batteryChracteristics->setCallbacks(new BatteryReadCallback());
    batService->start();


    batteryChracteristics->setValue(&batteryLevel, 1);
    batService->start();
    return batService;
}

NimBLEService* BLE::setupDeviceInfoService() {
    NimBLEService* dis = pServer->createService(GATT_DEVICE_INFO_SERVICE_UUID);
    dis->createCharacteristic(
        GATT_MANUFACTURER_NAME_CHAR_UUID,
        NIMBLE_PROPERTY::READ
    )->setValue("ESP32 BLE Sensor");
    dis->createCharacteristic(
        GATT_MODEL_NUMBER_CHAR_UUID,
        NIMBLE_PROPERTY::READ
    )->setValue("Model-X");
    dis->start();
    return dis;
}

NimBLEService* BLE::setupEncryptedCustomService() {
    NimBLEService*        custEncryptService = 
        pServer->createService(GATT_CUSTOM_ENCRYPTED_SERVICE_UUID);
        
    NimBLECharacteristic* pBeefCharacteristic =
    custEncryptService->createCharacteristic(GATT_CUSTOM_ENCRYPTED_CHAR_UUID,
                        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE |
                        /** Require a secure connection for read and write access */
                        NIMBLE_PROPERTY::READ_ENC | // only allow reading if paired / encrypted
                        NIMBLE_PROPERTY::WRITE_ENC  // only allow writing if paired / encrypted
    );
    pBeefCharacteristic->setValue("Custom Encrypted Data");
    pBeefCharacteristic->setCallbacks(&chrCallbacks);
    /**
     *  2902 and 2904 descriptors are a special case, when createDescriptor is called with
     *  either of those uuid's it will create the associated class with the correct properties
     *  and sizes. However we must cast the returned reference to the correct type as the method
     *  only returns a pointer to the base NimBLEDescriptor class.
     */
    NimBLE2904* pBeef2904 = pBeefCharacteristic->create2904();
    pBeef2904->setFormat(NimBLE2904::FORMAT_UTF8);
    pBeef2904->setCallbacks(&dscCallbacks);
    custEncryptService->start();
    return custEncryptService;
}

NimBLEService* BLE::setupCustomService() {
    //dynamically respond to read
    class AmountDataReadCallback : public NimBLECharacteristicCallbacks {
        void onRead(NimBLECharacteristic* pChar,NimBLEConnInfo& connInfo) override {
            uint8_t numDataPoints = NUM_DATA_POINTS; // your function or simulated value
            pChar->setValue(&numDataPoints, 1);
            Serial.printf("Number Data points read requested, responding with: %d%%\n", numDataPoints);
        }
    };

    NimBLEService*        customService = pServer->createService(GATT_CUSTOM_SERVICE_UUID);
    NimBLECharacteristic* customCharacteristics =
    customService->createCharacteristic(GATT_CUSTOM_CHAR_UUID,
                        NIMBLE_PROPERTY::READ | 
                        NIMBLE_PROPERTY::WRITE | 
                        NIMBLE_PROPERTY::NOTIFY);
    customCharacteristics->setValue("Custom Data");
    customCharacteristics->setCallbacks(&chrCallbacks);
    customCharacteristics->setCallbacks(new AmountDataReadCallback());


    /** Custom descriptor: Arguments are UUID, Properties, max length of the value in bytes */
    NimBLEDescriptor* pC01Ddsc =
        customCharacteristics->createDescriptor(GATT_CUSTOM_DESCRIPTOR_UUID,
                            NIMBLE_PROPERTY::READ | 
                            NIMBLE_PROPERTY::WRITE | 
                            NIMBLE_PROPERTY::WRITE_ENC,
                            20);
    pC01Ddsc->setValue("Send it back!");
    pC01Ddsc->setCallbacks(&dscCallbacks);
    customService->start();
    return customService;
}


/**
 * @brief Main loop for BLE operations.
 *
 * This function handles BLE notifications for connected clients, including heart rate and battery level updates.
 * It checks for connected devices and sends characteristic notifications for custom and standard services.
 * 
 * Flags used:
 * * - `goSleep`: If set, the ESP32 will enter deep sleep mode if no device is connected.
 * - Flag = 0b00000000: Indicates that the heart rate value is 8-bit and no extra information is included.
 *   This is set in the heart rate measurement characteristic data packet.
 *
 * Additional operations:
 * - If `goSleep` is set and no device is connected, the ESP32 enters deep sleep mode.
 * - If `dataReady` is set, the function sends additional data and resets the flag.
 *
 * @note The function uses analogRead to simulate heart rate data and manages BLE notifications accordingly.
 */
void BLE::loop(float* currentData)
{
    if (pServer->getConnectedCount()) 
    {
        NimBLEService* pSvc = pServer->getServiceByUUID(GATT_CUSTOM_SERVICE_UUID);
        if (pSvc) {
            NimBLECharacteristic* pChr = pSvc->getCharacteristic(GATT_CUSTOM_CHAR_UUID);
            if (pChr) {
                // Convert float data to uint8_t for BLE transmission
                memcpy(data, currentData, NUM_DATA_POINTS*sizeof(float));
                pChr->setValue(data, NUM_DATA_POINTS*sizeof(float));
                pChr->notify();
            }
        }

        pSvc = pServer->getServiceByUUID(GATT_HRS_SERVICE_UUID);
        if (pSvc) {
            NimBLECharacteristic* pChr = pSvc->getCharacteristic(GATT_HRS_MEASURE_CHAR_UUID);
            if (pChr) {
                heartRate = static_cast<uint8_t>(analogRead(32)/16);
                // Flag = 0b00000000 → 8-bit HR value, no extra info
                data[0] = 0x00; 
                data[1] = heartRate;
                pChr->setValue(data, 2);
                pChr->notify();
                //TODO:  Later delay should be controlled from frontend
                // For now to debug
                delay(100);
                // Serial.printf("Sent HR: %d bpm\n", heartRate);
            }
        }
    }

    if (goSleep)
    {
        if (!deviceConnected)
        {
            //Serial.println("Going to sleep");
            esp_sleep_enable_ext0_wakeup(GPIO_NUM_12, 1);
            esp_deep_sleep_start();
        }
        goSleep = false;
    }
    if (dataReady)
    {
        lastTimeDataSent = millis();
        dataReady = false;
        Serial.printf("timer interrupt %d \t", lastTimeDataSent);
        //sendData();
        Serial.printf("timer end interrupt %d \n", millis());
    }
}