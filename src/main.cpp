/*
 * Serial Echo Tool for Adafruit Feather NRF52840
 * 
 * This program receives data from Serial1 (Hardware UART on Rx/Tx pins)
 * and echoes it to USB Serial (Serial).
 * 
 * Connections:
 * - Serial1 RX: Pin 0 (default Rx)
 * - Serial1 TX: Pin 1 (default Tx)
 * - USB Serial: Built-in USB connection
 */

#define ADAFRUIT_FEATHER_NRF52840_EXPRESS

#include <Arduino.h>
#include <Adafruit_TinyUSB.h>

// Buffer for serial data
#define BUFFER_SIZE 256
uint8_t buffer[BUFFER_SIZE];

void setup() {
  // Initialize USB Serial with timeout
  Serial.begin(115200);
  delay(2000);
  
  // Wait up to 2 seconds for USB serial connection
  // This allows the device to enumerate properly
  unsigned long startTime = millis();
  while (!Serial && (millis() - startTime < 2000)) {
    delay(10);
  }
  
  // Initialize Hardware UART on Serial1 (Rx/Tx pins)
  Serial1.begin(115200);
  
  // These messages will only show if Serial is connected
  if (Serial) {
    Serial.println("Serial Echo Tool Started");
    Serial.println("Listening on Serial1 (Hardware UART)...");
    Serial.println("Data will be echoed to USB Serial");
  }
}

void loop() {
  // Check if data is available on Serial1 (Hardware UART)
  if (Serial1.available()) {
    int bytesRead = 0;
    
    // Read available bytes into buffer
    while (Serial1.available() && bytesRead < BUFFER_SIZE) {
      buffer[bytesRead] = Serial1.read();
      bytesRead++;
    }
    
    // Echo the data to USB Serial
    if (bytesRead > 0) {
      Serial.write(buffer, bytesRead);
    }
  }
  
  // Optional: Echo data from USB Serial back to Serial1
  // Uncomment the following block if you want bidirectional echo
  /*
  if (Serial.available()) {
    int bytesRead = 0;
    
    while (Serial.available() && bytesRead < BUFFER_SIZE) {
      buffer[bytesRead] = Serial.read();
      bytesRead++;
    }
    
    if (bytesRead > 0) {
      Serial1.write(buffer, bytesRead);
    }
  }
  */
}
