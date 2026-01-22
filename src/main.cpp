/*
 * WXT536 Weather Station Configuration Tool
 * For Adafruit Feather M4
 * 
 * Connections:
 *   Serial1 TX (pin 1) -> WXT536 RX
 *   Serial1 RX (pin 0) -> WXT536 TX
 *   Serial (USB) -> Computer terminal
 * 
 * Serial1: 19200 baud, 8N1 (default WXT536)
 * Serial: 115200 baud (USB to computer)
 */

#include <Arduino.h>

// Configuration
#define WXT536_BAUD 19200
#define USB_BAUD 115200
#define CMD_TIMEOUT 2000  // ms
#define MAX_RESPONSE 512

class WXT536Config {
private:
  String receiveResponse(uint16_t timeout_ms) {
    String response = "";
    unsigned long start = millis();
    
    while (millis() - start < timeout_ms) {
      while (Serial1.available()) {
        char c = Serial1.read();
        response += c;
        start = millis(); // Reset timeout on data
      }
      if (response.length() > 0 && millis() - start > 100) {
        break; // Got data and brief pause
      }
    }
    
    return response;
  }

public:
  bool begin() {
    Serial1.begin(WXT536_BAUD);
    delay(500);
    return true;
  }
  
  String sendCommand(String cmd, uint16_t wait_ms = 500) {
    // Ensure command ends with \r\n
    if (!cmd.endsWith("\r\n")) {
      cmd += "\r\n";
    }
    
    // Clear input buffer
    while (Serial1.available()) {
      Serial1.read();
    }
    
    // Send command
    Serial1.print(cmd);
    delay(wait_ms);
    
    // Get response
    return receiveResponse(CMD_TIMEOUT);
  }
  
  void getDeviceInfo() {
    Serial.println();
    Serial.println("============================================================");
    Serial.println("Device Information");
    Serial.println("============================================================");
    
    String response = sendCommand("?");
    Serial.println(response);
  }
  
  void getCurrentSettings() {
    Serial.println();
    Serial.println("============================================================");
    Serial.println("Current Settings (Summary)");
    Serial.println("============================================================");
    
    String response = sendCommand("0XU");
    Serial.println(response);
  }
  
  void viewAllParameters() {
    Serial.println();
    Serial.println("============================================================");
    Serial.println("All Configuration Parameters");
    Serial.println("============================================================");
    
    struct Param {
      char code;
      const char* desc;
    };
    
    Param params[] = {
      {'A', "Device Address (ASCII)"},
      {'M', "MODBUS Address (when in MODBUS mode)"},
      {'C', "Communication Protocol"},
      {'I', "Update Interval (seconds)"},
      {'S', "Serial Speed (baud rate)"},
      {'P', "Parity"},
      {'H', "Heating Control"},
      {'N', "Device Name"},
      {'D', "Precipitation Counter Reset"}
    };
    
    for (int i = 0; i < 9; i++) {
      String cmd = "0XU," + String(params[i].code);
      Serial.println();
      Serial.print(params[i].desc);
      Serial.print(" (");
      Serial.print(params[i].code);
      Serial.println("):");
      
      String response = sendCommand(cmd, 300);
      if (response.length() > 0) {
        Serial.print("  ");
        Serial.println(response);
      } else {
        Serial.println("  (not supported or no response)");
      }
    }
  }
  
  void changeAddress() {
    Serial.println();
    Serial.println("--- Change Device Address (ASCII Mode) ---");
    Serial.println("Valid addresses: 0-9, A-Z, a-z");
    Serial.println("Default is usually '0'");
    Serial.print("Enter new address (or 'c' to cancel): ");
    
    String addr = readLine();
    Serial.println(addr);
    
    if (addr.equalsIgnoreCase("c") || addr.length() == 0) {
      Serial.println("Cancelled.");
      return;
    }
    
    if (addr.length() != 1 || !isAlphaNumeric(addr.charAt(0))) {
      Serial.println("Invalid address!");
      return;
    }
    
    String cmd = "0XU,A=" + addr;
    Serial.print("Sending: ");
    Serial.println(cmd);
    
    String response = sendCommand(cmd);
    Serial.print("Response: ");
    Serial.println(response);
  }
  
  void changeProtocol() {
    Serial.println();
    Serial.println("--- Change Protocol ---");
    Serial.println("Available protocols (varies by model/firmware):");
    Serial.println();
    Serial.println("0 = ASCII (Automatic)");
    Serial.println("1 = NMEA 0183 (Automatic)");
    Serial.println("2 = ASCII (Polled)");
    Serial.println("3 = NMEA 0183 (Polled)");
    Serial.println("4 = MODBUS RTU");
    Serial.println("5 = SDI-12");
    Serial.println("6 = ASCII (Automatic with aR)");
    Serial.println();
    Serial.println("** WXT536 default is typically ASCII Polled (2) **");
    Serial.println("** MODBUS RTU requires MODBUS address configuration **");
    Serial.println();
    Serial.print("Select protocol (0-6, or 'c' to cancel): ");
    
    String choice = readLine();
    Serial.println(choice);
    
    if (choice.equalsIgnoreCase("c") || choice.length() == 0) {
      Serial.println("Cancelled.");
      return;
    }
    
    int proto = choice.toInt();
    if (proto < 0 || proto > 6 || (choice != "0" && proto == 0)) {
      Serial.println("Invalid choice!");
      return;
    }
    
    // Warn about MODBUS
    if (proto == 4) {
      Serial.println();
      Serial.println("** WARNING: Switching to MODBUS RTU **");
      Serial.println("You will need MODBUS client software to communicate after this.");
      Serial.println("Default MODBUS address is usually 1.");
      Serial.print("Continue? (yes/no): ");
      
      String confirm = readLine();
      Serial.println(confirm);
      
      if (!confirm.equalsIgnoreCase("yes")) {
        Serial.println("Cancelled.");
        return;
      }
    }
    
    String cmd = "0XU,C=" + choice;
    Serial.println();
    Serial.print("Sending: ");
    Serial.println(cmd);
    
    String response = sendCommand(cmd);
    Serial.print("Response: ");
    Serial.println(response);
    
    if (proto == 4 && response.indexOf("0XU,C=4") >= 0) {
      Serial.println();
      Serial.println("** Device now in MODBUS RTU mode **");
      Serial.println("You cannot use ASCII commands until you switch back.");
    }
  }
  
  void changeModbusAddress() {
    Serial.println();
    Serial.println("--- Change MODBUS Address ---");
    Serial.println("Valid range: 1-247");
    Serial.println("This only applies when protocol is set to MODBUS RTU (C=4)");
    Serial.println("Default is usually 1");
    Serial.println();
    Serial.print("Enter MODBUS address (or 'c' to cancel): ");
    
    String addr = readLine();
    Serial.println(addr);
    
    if (addr.equalsIgnoreCase("c") || addr.length() == 0) {
      Serial.println("Cancelled.");
      return;
    }
    
    int addr_int = addr.toInt();
    if (addr_int < 1 || addr_int > 247) {
      Serial.println("Address out of range!");
      return;
    }
    
    String cmd = "0XU,M=" + String(addr_int);
    Serial.print("Sending: ");
    Serial.println(cmd);
    
    String response = sendCommand(cmd);
    Serial.print("Response: ");
    Serial.println(response);
    Serial.println();
    Serial.print("MODBUS address set to ");
    Serial.println(addr_int);
  }
  
  void changeMode() {
    Serial.println();
    Serial.println("--- Change Communication Mode ---");
    Serial.println("P = Polled (query/response)");
    Serial.println("R = Continuous (automatic send)");
    Serial.println();
    Serial.println("Note: Mode is often controlled by Protocol setting");
    Serial.print("Select mode (P/R, or 'c' to cancel): ");
    
    String mode = readLine();
    mode.toUpperCase();
    Serial.println(mode);
    
    if (mode.equals("C") || mode.length() == 0) {
      Serial.println("Cancelled.");
      return;
    }
    
    if (!mode.equals("P") && !mode.equals("R")) {
      Serial.println("Invalid mode!");
      return;
    }
    
    String cmd = "0XU,M=" + mode;
    Serial.print("Sending: ");
    Serial.println(cmd);
    
    String response = sendCommand(cmd);
    Serial.print("Response: ");
    Serial.println(response);
  }
  
  void changeUpdateInterval() {
    Serial.println();
    Serial.println("--- Change Update Interval ---");
    Serial.println("Valid range: 0-3600 seconds");
    Serial.println("(Only applies in automatic/continuous mode)");
    Serial.println("0 = fastest possible updates");
    Serial.print("Enter interval in seconds (or 'c' to cancel): ");
    
    String interval = readLine();
    Serial.println(interval);
    
    if (interval.equalsIgnoreCase("c") || interval.length() == 0) {
      Serial.println("Cancelled.");
      return;
    }
    
    int interval_int = interval.toInt();
    if (interval_int < 0 || interval_int > 3600) {
      Serial.println("Interval out of range!");
      return;
    }
    
    String cmd = "0XU,I=" + String(interval_int);
    Serial.print("Sending: ");
    Serial.println(cmd);
    
    String response = sendCommand(cmd, 1000);
    Serial.print("Response: ");
    Serial.println(response);
  }
  
  void changeBaudRate() {
    Serial.println();
    Serial.println("--- Change Baud Rate ---");
    Serial.println("WARNING: This will change the WXT536 baud rate!");
    Serial.println("You will need to power cycle and update this sketch.");
    Serial.println();
    Serial.println("Supported rates:");
    Serial.println("1 = 1200");
    Serial.println("2 = 2400");
    Serial.println("4 = 4800");
    Serial.println("9 = 9600");
    Serial.println("19 = 19200");
    Serial.println("38 = 38400");
    Serial.println("57 = 57600");
    Serial.println("115 = 115200");
    Serial.println();
    Serial.print("Enter baud rate value (or 'c' to cancel): ");
    
    String choice = readLine();
    Serial.println(choice);
    
    if (choice.equalsIgnoreCase("c") || choice.length() == 0) {
      Serial.println("Cancelled.");
      return;
    }
    
    int baud_actual = 0;
    if (choice == "1") baud_actual = 1200;
    else if (choice == "2") baud_actual = 2400;
    else if (choice == "4") baud_actual = 4800;
    else if (choice == "9") baud_actual = 9600;
    else if (choice == "19") baud_actual = 19200;
    else if (choice == "38") baud_actual = 38400;
    else if (choice == "57") baud_actual = 57600;
    else if (choice == "115") baud_actual = 115200;
    else {
      Serial.println("Invalid baud rate!");
      return;
    }
    
    Serial.print("Change to ");
    Serial.print(baud_actual);
    Serial.print(" baud? (yes/no): ");
    
    String confirm = readLine();
    Serial.println(confirm);
    
    if (!confirm.equalsIgnoreCase("yes")) {
      Serial.println("Cancelled.");
      return;
    }
    
    String cmd = "0XU,S=" + choice;
    Serial.print("Sending: ");
    Serial.println(cmd);
    
    String response = sendCommand(cmd, 1000);
    Serial.print("Response: ");
    Serial.println(response);
    Serial.println();
    Serial.print("** Please update #define WXT536_BAUD to ");
    Serial.print(baud_actual);
    Serial.println(" **");
    Serial.println("** Then recompile and upload this sketch **");
    Serial.println("** Power cycle the WXT536 for change to take effect **");
  }
  
  void changeParity() {
    Serial.println();
    Serial.println("--- Change Parity ---");
    Serial.println("8N1 = 8 data bits, No parity, 1 stop bit (most common)");
    Serial.println("8E1 = 8 data bits, Even parity, 1 stop bit");
    Serial.println("8O1 = 8 data bits, Odd parity, 1 stop bit");
    Serial.println();
    Serial.println("0 = 8N1");
    Serial.println("1 = 8E1");
    Serial.println("2 = 8O1");
    Serial.println();
    Serial.print("Select parity (0-2, or 'c' to cancel): ");
    
    String choice = readLine();
    Serial.println(choice);
    
    if (choice.equalsIgnoreCase("c") || choice.length() == 0) {
      Serial.println("Cancelled.");
      return;
    }
    
    int parity = choice.toInt();
    if (parity < 0 || parity > 2 || (choice != "0" && parity == 0)) {
      Serial.println("Invalid choice!");
      return;
    }
    
    String cmd = "0XU,P=" + choice;
    Serial.print("Sending: ");
    Serial.println(cmd);
    
    String response = sendCommand(cmd);
    Serial.print("Response: ");
    Serial.println(response);
  }
  
  void testCommunication() {
    Serial.println();
    Serial.println("--- Communication Test ---");
    
    struct TestCmd {
      const char* cmd;
      const char* desc;
    };
    
    TestCmd commands[] = {
      {"?", "Device Info"},
      {"0R0", "All Data"},
      {"0R1", "Wind Data"},
      {"0R2", "PTU Data"}
    };
    
    for (int i = 0; i < 4; i++) {
      Serial.println();
      Serial.print(commands[i].desc);
      Serial.print(" (");
      Serial.print(commands[i].cmd);
      Serial.println("):");
      Serial.println("----------------------------------------");
      
      String response = sendCommand(commands[i].cmd);
      if (response.length() > 0) {
        Serial.println(response);
      } else {
        Serial.println("(no response)");
      }
      delay(500);
    }
  }
  
  void customCommand() {
    Serial.println();
    Serial.print("Enter command: ");
    String cmd = readLine();
    Serial.println(cmd);
    
    if (cmd.length() == 0) {
      Serial.println("Cancelled.");
      return;
    }
    
    Serial.print("Sending: ");
    Serial.println(cmd);
    
    String response = sendCommand(cmd);
    Serial.print("Response: ");
    Serial.println(response);
  }

private:
  String readLine() {
    String line = "";
    
    // Flush any pending input
    while (Serial.available()) {
      Serial.read();
    }
    
    // Wait for and read input
    while (true) {
      if (Serial.available()) {
        char c = Serial.read();
        
        if (c == '\n' || c == '\r') {
          if (line.length() > 0) {
            break;
          }
        } else if (c == 127 || c == 8) { // Backspace/DEL
          if (line.length() > 0) {
            line.remove(line.length() - 1);
            Serial.print("\b \b"); // Erase character
          }
        } else if (c >= 32 && c <= 126) { // Printable ASCII
          line += c;
          Serial.print(c); // Echo
        }
      }
    }
    
    return line;
  }
};

WXT536Config wxt;

void displayMenu() {
  Serial.println();
  Serial.println("============================================================");
  Serial.println("WXT536 Configuration Menu");
  Serial.println("============================================================");
  Serial.println("1.  View Device Info");
  Serial.println("2.  View Current Settings (Summary)");
  Serial.println("3.  View All Parameters (Detailed)");
  Serial.println("4.  Change Device Address (ASCII)");
  Serial.println("5.  Change Protocol (ASCII/NMEA/MODBUS/SDI-12)");
  Serial.println("6.  Change MODBUS Address");
  Serial.println("7.  Change Communication Mode (P/R)");
  Serial.println("8.  Change Update Interval");
  Serial.println("9.  Change Baud Rate");
  Serial.println("10. Change Parity");
  Serial.println("11. Test Communication");
  Serial.println("12. Send Custom Command");
  Serial.println("0.  Restart");
  Serial.println("============================================================");
  Serial.print("Select option: ");
}

void setup() {
  // Initialize USB Serial
  Serial.begin(USB_BAUD);
  while (!Serial) {
    delay(10); // Wait for USB serial
  }
  
  delay(3000); // Give user time to open terminal
  
  Serial.println("============================================================");
  Serial.println("WXT536 Configuration Tool - Feather M4");
  Serial.println("============================================================");
  Serial.println();
  Serial.print("Initializing Serial1 at ");
  Serial.print(WXT536_BAUD);
  Serial.println(" baud...");
  
  // Initialize WXT536 Serial
  if (wxt.begin()) {
    Serial.println("Connected to WXT536");
  } else {
    Serial.println("Failed to initialize Serial1!");
  }
  
  Serial.println();
  Serial.println("Ready!");
}

void loop() {
  displayMenu();
  
  // Wait for input
  while (!Serial.available()) {
    delay(10);
  }
  
  String input = "";
  while (Serial.available()) {
    char c = Serial.read();
    if (c >= '0' && c <= '9') {
      input += c;
    }
    delay(2);
  }
  
  Serial.println(input);
  
  int choice = input.toInt();
  
  switch (choice) {
    case 0:
      Serial.println("\nRestarting...");
      delay(1000);
      setup();
      break;
    case 1:
      wxt.getDeviceInfo();
      break;
    case 2:
      wxt.getCurrentSettings();
      break;
    case 3:
      wxt.viewAllParameters();
      break;
    case 4:
      wxt.changeAddress();
      break;
    case 5:
      wxt.changeProtocol();
      break;
    case 6:
      wxt.changeModbusAddress();
      break;
    case 7:
      wxt.changeMode();
      break;
    case 8:
      wxt.changeUpdateInterval();
      break;
    case 9:
      wxt.changeBaudRate();
      break;
    case 10:
      wxt.changeParity();
      break;
    case 11:
      wxt.testCommunication();
      break;
    case 12:
      wxt.customCommand();
      break;
    default:
      Serial.println("Invalid option!");
      break;
  }
  
  Serial.println();
  Serial.println("Press Enter to continue...");
  
  // Wait for Enter key
  while (!Serial.available()) {
    delay(10);
  }
  while (Serial.available()) {
    Serial.read();
  }
}
