#include "pulseOximeter.h"
float globalFloatData[NUM_DATA_POINTS];

void PulseOximeter::init(){
    Wire.setPins(POX_I2C_SDA, POX_I2C_SCL);
    if(sensor.begin() && sensor.setSamplingRate(kSamplingRate)) { 
        Serial.println("Sensor initialized");
    }
    else {
        Serial.println("Sensor not found");  
        while(1);
    }
}
// uint8_t counter_test = 4;
bool PulseOximeter::read_pox(float* data){
    bool dataReady = false;
    float localFloatData[NUM_DATA_POINTS];
    auto sample = sensor.readSample(1000);
    float current_value_red = sample.red;
    float current_value_ir = sample.ir;
    // Detect Finger using raw sensor value
    if(sample.red > kFingerThreshold) {
        if(millis() - finger_timestamp > kFingerCooldownMs) {
            finger_detected = true;
        }
    }
    else {
        // Reset values if the finger is removed
        differentiator.reset();
        averager_bpm.reset();
        averager_r.reset();
        averager_spo2.reset();
        low_pass_filter_red.reset();
        low_pass_filter_ir.reset();
        high_pass_filter.reset();
        stat_red.reset();
        stat_ir.reset();
        
        finger_detected = false;
        finger_timestamp = millis();
    }

    if(finger_detected) {
        current_value_red = low_pass_filter_red.process(current_value_red);
        current_value_ir = low_pass_filter_ir.process(current_value_ir);

        // Statistics for pulse oximetry
        stat_red.process(current_value_red);
        stat_ir.process(current_value_ir);

        // Heart beat detection using value for red LED
        float current_value = high_pass_filter.process(current_value_red);
        float current_diff = differentiator.process(current_value);

        // Valid values?
        if(!isnan(current_diff) && !isnan(last_diff)) {
            
            // Detect Heartbeat - Rising Edge Threshold
            // Detect Heartbeat - Zero-Crossing
            if(last_diff > 0 && current_diff < 0) {
                crossed = true;
                crossed_time = millis();
            }
            else if(current_diff > 0) {
                // Serial.println("Resetting crossed state");
                crossed = false;
            }
            // Detect Heartbeat - Falling Edge Threshold
            if(crossed && current_diff < kEdgeThreshold) {
                if(last_heartbeat != 0 && crossed_time - last_heartbeat > 300) {
                    // Show Results
                    int bpm = 60000/(crossed_time - last_heartbeat);
                    float rred = (stat_red.maximum()-stat_red.minimum())/stat_red.average();
                    float rir = (stat_ir.maximum()-stat_ir.minimum())/stat_ir.average();
                    float r = rred/rir;
                    float spo2 = kSpO2_A * r * r + kSpO2_B * r + kSpO2_C;
                    
                    if(bpm > 45 && bpm < 250) {
                        // Average?
                        if(kEnableAveraging) {
                            int average_bpm = averager_bpm.process(bpm);
                            int average_r = averager_r.process(r);
                            int average_spo2 = averager_spo2.process(spo2);
                
                            // Show if enough samples have been collected
                            if(averager_bpm.count() >= kSampleThreshold) {
                                Serial.print("Time (ms): ");
                                Serial.println(millis()); 
                                Serial.print("Heart Rate (avg, bpm): ");
                                // TODO: put in heart rate notify
                                localFloatData[1] = (float)average_bpm * 1.0;
                                Serial.println(average_bpm);
                                Serial.print("R-Value (avg): ");
                                Serial.println(average_r);  
                                Serial.print("SpO2 (avg, %): ");
                                Serial.println(average_spo2);  
                            }
                        }
                        else {
                            Serial.print("Time (ms): ");
                            Serial.println(millis()); 
                            Serial.print("Heart Rate (current, bpm): ");
                            Serial.println(bpm);  
                            Serial.print("R-Value (current): ");
                            Serial.println(r);
                            Serial.print("SpO2 (current, %): ");
                            Serial.println(spo2); 
                            localFloatData[0] = (float)0 * 1.0; 
                            localFloatData[1] = (float)bpm * 1.0; 
                            localFloatData[2] = (float)r * 1.0;
                            localFloatData[3] = (float)spo2 * 1.0;
                            localFloatData[4] = (float)bpm * 1.0;
                            dataReady = true;
                        }
                  }
                  else {
                        Serial.printf("Invalid Heart Rate, %d bpm\n", bpm);
                  }
                  // Reset statistic
                  stat_red.reset();
                  stat_ir.reset();
                }
                crossed = false;
                last_heartbeat = crossed_time;
            }
        }
        last_diff = current_diff;
    }
    // localFloatData[0] = 33+counter_test;
    // localFloatData[1] = 515+counter_test;
    // localFloatData[2] = 2192+counter_test;
    // localFloatData[3] = 1282+counter_test;
    // localFloatData[4] = 9817;

    // memset(globalFloatData,0,NUM_DATA_POINTS);
    // memcpy(globalFloatData,localFloatData,NUM_DATA_POINTS*sizeof(float));
    memcpy(data,localFloatData,NUM_DATA_POINTS*sizeof(float));

    // counter_test = counter_test + 4 ;
    return dataReady;
}  