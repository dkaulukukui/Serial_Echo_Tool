# Serial Echo Tool - Adafruit Feather NRF52840

This PlatformIO project implements a serial echo tool for the Adafruit Feather NRF52840 board.

## Functionality

The device receives serial UART data on Serial1 (hardware UART pins Rx/Tx) and echoes it to USB Serial for monitoring.

## Pin Connections

- **Serial1 RX**: Pin 0 (default hardware Rx)
- **Serial1 TX**: Pin 1 (default hardware Tx)
- **USB Serial**: Built-in USB connection (appears as COM port on computer)

## Hardware Setup

1. Connect your external UART device to:
   - TX from external device → RX (Pin 0) on Feather
   - RX from external device → TX (Pin 1) on Feather
   - GND from external device → GND on Feather

2. Connect the Feather to your computer via USB

## Building and Uploading

```bash
# Build the project
pio run

# Upload to board
pio run --target upload

# Open serial monitor
pio device monitor
```

## Serial Monitor

The USB serial monitor will display all data received on Serial1 at 115200 baud.

## Optional: Bidirectional Echo

To enable echoing data from USB Serial back to Serial1, uncomment the bidirectional block in `main.cpp`.
