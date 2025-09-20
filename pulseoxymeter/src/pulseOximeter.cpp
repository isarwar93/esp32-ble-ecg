#include "pulseOximeter.h"

#include <Wire.h>
#include "MAX30105.h"

#include "heartRate.h"

MAX30105 particleSensor;

const byte RATE_SIZE = 4; //Increase this for more averaging. 4 is good.
byte rates[RATE_SIZE]; //Array of heart rates
byte rateSpot = 0;
long lastBeat = 0; //Time at which the last beat occurred

float beatsPerMinute;
int beatAvg;

float globalFloatData[NUM_DATA_POINTS];

void PulseOximeter::init(){
    Wire.setPins(POX_I2C_SDA, POX_I2C_SCL);

    // Initialize sensor
  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) //Use default I2C port, 400kHz speed
  {
    Serial.println("MAX30105 was not found. Please check wiring/power. ");
    while (1);
  }
  Serial.println("Place your index finger on the sensor with steady pressure.");

  particleSensor.setup(); //Configure sensor with default settings
  particleSensor.setPulseAmplitudeRed(0x0A); //Turn Red LED to low to indicate sensor is running
  particleSensor.setPulseAmplitudeGreen(0); //Turn off Green LED
   
  
  
//   if(sensor.begin() && sensor.setSamplingRate(kSamplingRate)) { 
//         Serial.println("Sensor initialized");
//     }
//     else {
//         Serial.println("Sensor not found");  
//         while(1);
//     }
}

bool PulseOximeter::read_pox(float* data){
    bool dataReady = false;
    float localFloatData[NUM_DATA_POINTS];
    long irValue = particleSensor.getIR();

    if (checkForBeat(irValue) == true)
    {
        //We sensed a beat!
        long delta = millis() - lastBeat;
        lastBeat = millis();

        beatsPerMinute = 60 / (delta / 1000.0);

        if (beatsPerMinute < 255 && beatsPerMinute > 20)
        {
            rates[rateSpot++] = (byte)beatsPerMinute; //Store this reading in the array
            rateSpot %= RATE_SIZE; //Wrap variable

            //Take average of readings
            beatAvg = 0;
            for (byte x = 0 ; x < RATE_SIZE ; x++)
                beatAvg += rates[x];
            beatAvg /= RATE_SIZE;

            Serial.print("IR=");
            Serial.print(irValue);
            Serial.print(", BPM=");
            Serial.print(beatsPerMinute);
            Serial.print(", Avg BPM=");
            Serial.print(beatAvg);
            Serial.println();

            localFloatData[0] = (float)beatAvg * 1.0; 
            // localFloatData[1] = (float)average_spo2 * 1.0; 
            dataReady = true;
        }
    }

    //   Serial.print("IR=");
    //   Serial.print(irValue);
    //   Serial.print(", BPM=");
    //   Serial.print(beatsPerMinute);
    //   Serial.print(", Avg BPM=");
    //   Serial.print(beatAvg);

    //   if (irValue < 50000)
    //     Serial.println(" No finger?");

    //   Serial.println();










    // float localFloatData[NUM_DATA_POINTS];
    // auto sample = sensor.readSample(1000);
    // float current_value_red = sample.red;
    // float current_value_ir = sample.ir;
    // // Detect Finger using raw sensor value
    // if(sample.red > kFingerThreshold) {
    //     if(millis() - finger_timestamp > kFingerCooldownMs) {
    //         finger_detected = true;
    //     }
    // }
    // else {
    //     // Reset values if the finger is removed
    //     differentiator.reset();
    //     averager_bpm.reset();
    //     averager_r.reset();
    //     averager_spo2.reset();
    //     low_pass_filter_red.reset();
    //     low_pass_filter_ir.reset();
    //     high_pass_filter.reset();
    //     stat_red.reset();
    //     stat_ir.reset();
        
    //     finger_detected = false;
    //     finger_timestamp = millis();
    // }

    // if(finger_detected) {
    //     current_value_red = low_pass_filter_red.process(current_value_red);
    //     current_value_ir = low_pass_filter_ir.process(current_value_ir);

    //     // Statistics for pulse oximetry
    //     stat_red.process(current_value_red);
    //     stat_ir.process(current_value_ir);

    //     // Heart beat detection using value for red LED
    //     float current_value = high_pass_filter.process(current_value_red);
    //     float current_diff = differentiator.process(current_value);

    //     // Valid values?
    //     if(!isnan(current_diff) && !isnan(last_diff)) {
            
    //         // Detect Heartbeat - Rising Edge Threshold
    //         // Detect Heartbeat - Zero-Crossing
    //         if(last_diff > 0 && current_diff < 0) {
    //             crossed = true;
    //             crossed_time = millis();
    //         }
    //         else if(current_diff > 0) {
    //             // Serial.println("Resetting crossed state");
    //             crossed = false;
    //         }
    //         // Detect Heartbeat - Falling Edge Threshold
    //         if(crossed && current_diff < kEdgeThreshold) {
    //             if(last_heartbeat != 0 && crossed_time - last_heartbeat > 300) {
    //                 // Show Results
    //                 int bpm = 60000/(crossed_time - last_heartbeat);
    //                 float rred = (stat_red.maximum()-stat_red.minimum())/stat_red.average();
    //                 float rir = (stat_ir.maximum()-stat_ir.minimum())/stat_ir.average();
    //                 float r = rred/rir;
    //                 float spo2 = kSpO2_A * r * r + kSpO2_B * r + kSpO2_C;
                    
    //                 if(bpm > 45 && bpm < 250) {
    //                     // Average?
    //                     if(kEnableAveraging) {
    //                         int average_bpm = averager_bpm.process(bpm);
    //                         int average_r = averager_r.process(r);
    //                         int average_spo2 = averager_spo2.process(spo2);
                
    //                         // Show if enough samples have been collected
    //                         if(averager_bpm.count() >= kSampleThreshold) {
    //                             Serial.print("Time (ms): ");
    //                             Serial.println(millis()); 
    //                             Serial.print("Heart Rate (avg, bpm): ");
    //                             // TODO: put in heart rate notify
    //                             localFloatData[1] = (float)average_bpm * 1.0;
    //                             Serial.println(average_bpm);
    //                             Serial.print("R-Value (avg): ");
    //                             Serial.println(average_r);  
    //                             Serial.print("SpO2 (avg, %): ");
    //                             Serial.println(average_spo2); 
    //                             localFloatData[0] = (float)average_bpm * 1.0; 
    //                             localFloatData[1] = (float)average_spo2 * 1.0; 
    //                             localFloatData[2] = (float)average_r * 1.0; 
    //                             dataReady = true;
    //                         }
    //                     }
    //                     else {
    //                         Serial.print("Time (ms): ");
    //                         Serial.println(millis()); 
    //                         Serial.print("Heart Rate (current, bpm): ");
    //                         Serial.println(bpm);  
    //                         Serial.print("R-Value (current): ");
    //                         Serial.println(r);
    //                         Serial.print("SpO2 (current, %): ");
    //                         Serial.println(spo2); 
    //                         localFloatData[0] = (float)bpm * 1.0; 
    //                         localFloatData[1] = (float)spo2 * 1.0; 
    //                         localFloatData[2] = (float)r * 1.0;
    //                         dataReady = true;
    //                     }
    //               }
    //               else {
    //                     Serial.printf("Invalid Heart Rate, %d bpm\n", bpm);
    //               }
    //               // Reset statistic
    //               stat_red.reset();
    //               stat_ir.reset();
    //             }
    //             crossed = false;
    //             last_heartbeat = crossed_time;
    //         }
    //     }
    //     last_diff = current_diff;
    // }




    memcpy(data,localFloatData,NUM_DATA_POINTS*sizeof(float));
    return dataReady;
}  