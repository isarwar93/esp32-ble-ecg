# ESP32 BLE Pulse Oximeter/ECG

A real-time pulse oximeter and ECG monitoring device using ESP32 microcontroller with Bluetooth Low Energy (BLE) connectivity. This project implements a wearable health monitoring system that measures heart rate, blood oxygen saturation (SpO2), and ECG signals, transmitting data wirelessly to compatible devices.

## Features

- **Real-time Monitoring**: Continuous heart rate and SpO2 measurement
- **BLE Connectivity**: Wireless data transmission using NimBLE stack
- **Multiple GATT Services**: Heart Rate, Pulse Oximeter, Device Info, Battery, and Custom services
- **High Sampling Rate**: 400 Hz sensor sampling with 20 Hz data transmission
- **Dual-core Processing**: Separate tasks for sensor reading and BLE communication
- **Cross-platform Testing**: Python script for Linux BLE testing and data reception

## Hardware Requirements

- ESP32 development board (Lolin32 recommended)
- MAX30102 pulse oximeter sensor
- Compatible BLE central device (smartphone, computer, etc.)

## Software Requirements

- [PlatformIO](https://platformio.org/) for firmware development
- Arduino framework
- Python 3.x for testing scripts (Linux)

## Project Structure

```
esp32-ble-ecg/
├── pulseoxymeter/          # Main ESP32 firmware project
│   ├── platformio.ini      # PlatformIO configuration
│   ├── include/            # Header files
│   │   ├── ble.h           # BLE service definitions
│   │   ├── config.h        # Configuration constants
│   │   ├── filters.h       # Signal processing filters
│   │   ├── nimble.hpp      # NimBLE wrapper
│   │   ├── pulseOximeter.h # Pulse oximeter interface
│   │   └── utils.h         # Utility functions
│   ├── lib/                # Project-specific libraries
│   ├── src/                # Source code
│   │   ├── ble.cpp         # BLE implementation
│   │   ├── main.cpp        # Main application
│   │   ├── pulseOximeter.cpp # Sensor interface
│   │   └── utils.cpp       # Utility implementations
│   └── test/               # Unit tests
├── py-linux-test/          # Python BLE testing utilities
│   └── ble-test.py         # BLE connection and data reading script
├── LICENSE                 # Project license
├── logsanalysis.md         # BLE connection logs and analysis
└── README.md               # This file
```

## Setup and Installation

### 1. ESP32 Firmware

1. Install PlatformIO IDE or CLI
2. Clone this repository
3. Open the `pulseoxymeter` folder in PlatformIO
4. Connect your ESP32 board
5. Build and upload the firmware:
   ```bash
   pio run -t upload
   ```

### 2. Linux Testing (Optional)

For testing BLE connectivity on Linux systems:

1. Ensure BlueZ is installed and Bluetooth adapter is available
2. Install Python dependencies:
   ```bash
   pip install pygobject
   ```
3. Run the test script:
   ```bash
   python py-linux-test/ble-test.py
   ```

## Configuration

### BLE Services

The device implements the following GATT services:

- **Heart Rate Service** (0x180D): Standard heart rate measurements
- **Pulse Oximeter Service** (0x1822): SpO2 and pulse rate data
- **Device Information Service** (0x180A): Manufacturer and model info
- **Battery Service** (0x180F): Battery level monitoring
- **Custom Services**: Additional data channels

### Sensor Configuration

- Sampling Rate: 400 Hz
- Transmission Rate: 20 Hz
- Edge Detection Threshold: -2000.0
- Filter Cutoffs: Low-pass 5.0 Hz, High-pass 0.5 Hz

## Usage

1. Power on the ESP32 device
2. The device will start advertising BLE services
3. Connect from a BLE central device
4. Subscribe to desired characteristics for real-time data
5. Monitor heart rate and SpO2 readings

## BLE Connection Logs

Connection logs and troubleshooting information are available in `logsanalysis.md`.

## Contributing

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Test thoroughly
5. Submit a pull request

## License

This project is licensed under the terms specified in the LICENSE file.

## References

- [ESP32 Documentation](https://docs.espressif.com/projects/esp32/)
- [PlatformIO](https://platformio.org/)
- [NimBLE Arduino](https://github.com/h2zero/NimBLE-Arduino)
- [MAX30102 Library](https://github.com/sparkfun/SparkFun_MAX3010x_Sensor_Library)