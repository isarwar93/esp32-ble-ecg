#ifndef PULSE_OXIMETER_H
#define PULSE_OXIMETER_H
#include "config.h"
#include <MAX3010x.h>
#include "filters.h"

// 1. kEdgeThreshold = -2000.0
//     What it does: Used for detecting peaks or edges in the filtered IR signal to detect heartbeats.
//     How to adjust:
//         If heartbeats are not detected, try decreasing (more negative) this threshold, e.g., -3000.0.
//         If there are too many false detections, increase it, e.g., -1000.0.
//         The optimal value depends on signal amplitude after filtering. You might want to log the filtered signal to see typical values.
// Edge Detection Threshold (decrease for MAX30100)
// const float kEdgeThreshold = -2000.0;
const float kEdgeThreshold = -2000.0;


//     Low-pass filter: Removes high-frequency noise.
//     High-pass filter: Removes slow drift (baseline wandering).
// Adjustments:
//     If  getting too much noise, lower kLowPassCutoff (e.g., 0.5).
//     If the baseline drifts too much, increase kHighPassCutoff (e.g., 0.5).
//     Note: Cutoffs should be in Hz and chosen relative to your sampling rate (400 Hz). 
//For heart rate signals, the range of interest is usually 0.5–4 Hz.
// Filters
// const float kLowPassCutoff = 5.0;
// const float kHighPassCutoff = 0.5;

const float kLowPassCutoff = 1.0; // Low-pass filter cutoff frequency in Hz
const float kHighPassCutoff = 0.1;

// Averaging
const bool kEnableAveraging = false;
const int kAveragingSamples = 5;
const int kSampleThreshold = 5;


class PulseOximeter{
public:
    void init();
    void loop();

private:
    // Sensor (adjust to your sensor type)
    MAX30102 sensor;
    MAX30102::SamplingRate kSamplingRate = sensor.SAMPLING_RATE_400SPS;
    const float kSamplingFrequency = 400.0;

    // Finger Detection Threshold and Cooldown
    const unsigned long kFingerThreshold = 10000;
    const unsigned int kFingerCooldownMs = 500;

    // const unsigned long kFingerThreshold = 30;
    // const unsigned int kFingerCooldownMs = 50;

    //--------  Filters ------------------

    // Filter Instances
    LowPassFilter low_pass_filter_red{kLowPassCutoff, kSamplingFrequency};
    LowPassFilter low_pass_filter_ir{kLowPassCutoff, kSamplingFrequency};
    HighPassFilter high_pass_filter{kHighPassCutoff, kSamplingFrequency};
    Differentiator differentiator{kSamplingFrequency};
    MovingAverageFilter<kAveragingSamples> averager_bpm;
    MovingAverageFilter<kAveragingSamples> averager_r;
    MovingAverageFilter<kAveragingSamples> averager_spo2;

    // Statistic for pulse oximetry
    MinMaxAvgStatistic stat_red;
    MinMaxAvgStatistic stat_ir;

    // R value to SpO2 calibration factors
    // See https://www.maximintegrated.com/en/design/technical-documents/app-notes/6/6845.html
    float kSpO2_A = 1.5958422;
    float kSpO2_B = -34.6596622;
    float kSpO2_C = 112.6898759;

    // Timestamp of the last heartbeat
    long last_heartbeat = 0;

    // Timestamp for finger detection
    long finger_timestamp = 0;
    bool finger_detected = false;

    // Last diff to detect zero crossing
    float last_diff = NAN;
    bool crossed = false;
    long crossed_time = 0;

};
#endif