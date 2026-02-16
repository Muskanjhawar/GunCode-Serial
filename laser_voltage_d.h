#include "tagger.h"
#include "neopixel.h"
#define VOLTAGE_PIN 14  // ADC pin for voltage divider
#define R1 33000.0      // Resistor R1 in the voltage divider (33kΩ)
#define R2 22000.0      // Resistor R2 in the voltage divider (22kΩ)
#define NUM_READINGS 100 // Number of readings to average
#define READ_INTERVAL 5 // Interval between readings in milliseconds

//int averagePercentage = 0; // Define this variable that was commented out
float readings[NUM_READINGS];  // Array to store the last NUM_READINGS
int currentIndex = 0;          // Index for the current reading
unsigned long lastReadTime = 0; // Stores the last reading time
bool readingsStable = false;   // Flag to indicate if readings are stable
int readingsCount = 0;         // Counter for number of readings taken

void emitEvents(const String& eventName, const JsonObject& eventData);

void setup_battery() {
  // Initialize the readings array with zeros
  for (int i = 0; i < NUM_READINGS; i++) {
    readings[i] = 0;
  }
  readingsStable = false;
  readingsCount = 0;
}

void battery() {
  // Check if enough time has passed since the last reading
  if (millis() - lastReadTime >= READ_INTERVAL) {
    lastReadTime = millis();  // Update the last reading time
    
    // Take one reading and store it in the readings array
    int rawValue = analogRead(VOLTAGE_PIN);
    float measuredVoltage = (rawValue / 4095.0) * 3.3; // Convert ADC reading to voltage
    float batteryVoltage = measuredVoltage * ((R1 + R2) / R2); // Calculate actual battery voltage
    readings[currentIndex] = batteryVoltage;  // Store the reading
    currentIndex = (currentIndex + 1) % NUM_READINGS;  // Move to the next index
    
    // Increment readings counter until we've filled the array
    if (readingsCount < NUM_READINGS) {
      readingsCount++;
      if (readingsCount == NUM_READINGS) {
        readingsStable = true; // We now have enough readings
      }
    }
    
    // Calculate the average of the stored readings
    float totalVoltage = 0;
    for (int i = 0; i < NUM_READINGS; i++) {
      totalVoltage += readings[i];
    }
    float averagedVoltage = totalVoltage / NUM_READINGS;
    
    // Map the averaged voltage to battery percentage (adjust these values for your battery)
    averagePercentage = map(averagedVoltage * 100, 600, 800, 0, 100); // Scale for 6.0V to 8.4V
    if (averagePercentage < 0) {
      averagePercentage = 0;
    }
    else if (averagePercentage > 100) {
      averagePercentage = 100;
    }
//    Serial.print("average perecentage : ");
//    Serial.println(averagePercentage);
    // Only send the battery update if readings are stable and batteryFlag is true
    if (readingsStable && batteryFlag && averagePercentage != 0) {
      DynamicJsonDocument hitDoc(256);
      // Create event data
      hitDoc["battery"] = averagePercentage;
      emitEvents("device.update", hitDoc.as<JsonObject>());
      
      // Set tagger LEDs according to the Team Id
      JsonObject payload = hitDoc.createNestedObject("vest");
      payload["macAddress"] = vID;
      payload["ipAddress"] = vIp;
      //    payload["battery"] = vBattery;
      
      // Emit hit data to the server
      emitEvents("device.update", hitDoc.as<JsonObject>());
      batteryFlag = false;
    }
    
    if (GAME.state != "running" && socketIO.isConnected() && WiFi.status() == WL_CONNECTED) {
      signalAndbattery(ST77XX_GREEN, averagePercentage, deviceId);
    }
  }
}
