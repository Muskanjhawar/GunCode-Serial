#ifndef BLE_H
#define BLE_H

#include <NimBLEDevice.h>
#include <algorithm>
#include "tagger.h"
#include "display.h"
uint32_t macFirst, macSecond;
// Define your service and characteristic UUIDs
static NimBLEUUID serviceUUID("4fafc201-1fb5-459e-8fcc-c5c9c331914b"); // Example service UUID (Battery Service)
static NimBLEUUID characteristicUUID("beb5483e-36e1-4688-b7f5-ea07361b26a8"); // Example characteristic UUID (Battery Level)

bool dataReceived = false;
// Declare global variables
NimBLEServer *pServer = nullptr;
NimBLEService *pService = nullptr;
NimBLECharacteristic *pCharacteristic = nullptr;

void handleHit(String id , String teamId, int damage, String flag);
void emitEvents(const String& eventName, const JsonObject& eventData);

class MyServerCallbacks : public NimBLEServerCallbacks {
    void onConnect(NimBLEServer* pServer) override {
      deviceConnected = true;
      Serial.println("Client connected");
      signalAndbattery(ST77XX_GREEN, averagePercentage, deviceId);
    }

    void onDisconnect(NimBLEServer* pServer) override {
      deviceConnected = false;
      Serial.println("Client disconnected");
      signalAndbattery(ST77XX_GREEN, averagePercentage, deviceId);
      DynamicJsonDocument hitDoc(256);

      JsonObject payload = hitDoc.createNestedObject("vest");

      payload["macAddress"] = vID;
      payload["connected"] = false;
      //            payload["battery"] = vBattery;

      // Emit hit data to the server
      emitEvents("device.update", hitDoc.as<JsonObject>());
      NimBLEDevice::startAdvertising();
    }
};

// Function to send custom string data to the client
void sendDataToClient(const String& data) {
  if (deviceConnected && pCharacteristic != nullptr) {
    std::string stdData = std::string(data.c_str());
    pCharacteristic->setValue(stdData);
    pCharacteristic->notify();
    delay(100);  //____________________________________***********************______________________________________
    Serial.println("Data sent to client:");
    Serial.println(data);
  } else {
    Serial.println("No client connected or characteristic not initialized");
  }
}

class MyCharacteristicCallbacks : public NimBLECharacteristicCallbacks {
    void onRead(NimBLECharacteristic* pCharacteristic) override {
      Serial.println("Characteristic read");
      // Provide dynamic data to the client
      std::string dataToSend = "Hello from server";
      pCharacteristic->setValue(dataToSend);
    }

    void onWrite(NimBLECharacteristic* pCharacteristic) override {
      std::string value = pCharacteristic->getValue();
      Serial.print("Characteristic written: ");
      Serial.println(value.c_str());
      String receivedString = value.c_str();
      Serial.print("Received string gun: ");
      Serial.println(receivedString);
      char prefix = receivedString.charAt(0);
      Serial.println(prefix);
      switch (prefix) {
        case 'B':
          {
            vBattery = receivedString.substring(2);
            Serial.print("vBattery: ");
            Serial.println(vBattery);
            // Create a JSON object for hit data
            DynamicJsonDocument hitDoc(256);

            JsonObject payload = hitDoc.createNestedObject("vest");

            payload["macAddress"] = vID;
            payload["ipAddress"] = vIp;
            payload["battery"] = vBattery;
            payload["connected"] = true;
            // Emit hit data to the server
            emitEvents("device.update", hitDoc.as<JsonObject>());

          } break;
        case 'L':
          {
            if (!isDead) {
              String teamID = receivedString.substring(3, 5);
              String taggerID = receivedString.substring(5, 7);
              String damageStr = receivedString.substring(7);
              if ((teamID >= "00" && teamID <= "32") && ((taggerID >= "01" && taggerID <= "32") || taggerID == "A1" || taggerID == "A2" || taggerID == "D1" || taggerID == "D2")) {
                Serial.println("2");
                int damage = damageStr.toInt();
                if (damage >= 0 && damage <= INT_MAX) {
                  Serial.println("1");
                  handleHit(taggerID, teamID, damage, "1");
                }
                else {
                  sendDataToClient("Invalid Hit");
                }
              }
            }
            else {
              sendDataToClient("H_invalidhit");
            }
          } break;
        case 'M':
          {
            if (!isDead) {
              String teamID = receivedString.substring(3, 5);
              String taggerID = receivedString.substring(5, 7);
              String damageStr = receivedString.substring(7);
              if ((teamID >= "00" && teamID <= "32") && ((taggerID >= "01" && taggerID <= "32") || taggerID == "A1" || taggerID == "A2" || taggerID == "D1" || taggerID == "D2")) {
                Serial.println("2");
                int damage = damageStr.toInt();
                if (damage >= 0 && damage <= INT_MAX) {
                  Serial.println("1");
                  handleHit(taggerID, teamID, damage, "3");
                }
              }
              else {
                sendDataToClient("H_invalidhit");
              }
            }
            else {
              sendDataToClient("H_invalidhit");
            }

          } break;
        case 'I':
          {
            vID = receivedString.substring(2);
            Serial.print("vID: ");
            Serial.println(vID);
            // Create a JSON object for hit data
            DynamicJsonDocument hitDoc(256);

            JsonObject payload = hitDoc.createNestedObject("vest");

            payload["macAddress"] = vID;
            payload["ipAddress"] = vIp;
            payload["connected"] = true;
            //            payload["battery"] = vBattery;

            // Emit hit data to the server
            emitEvents("device.update", hitDoc.as<JsonObject>());

          } break;
        case 'J':
          {
            vIp = receivedString.substring(2);
            Serial.print("vIp: ");
            Serial.println(vIp);
            // Create a JSON object for hit data
            DynamicJsonDocument hitDoc(256);

            JsonObject payload = hitDoc.createNestedObject("vest");

            payload["macAddress"] = vID;
            payload["ipAddress"] = vIp;
            payload["connected"] = true;
            //            payload["battery"] = vBattery;

            // Emit hit data to the server
            emitEvents("device.update", hitDoc.as<JsonObject>());

          } break;
        case 'Z':
          send_Cli = true;
      }
    }
};

// Task for BLE setup
void setupBLE(void *parameter) {
  // Measure initial stack usage
  UBaseType_t uxHighWaterMark = uxTaskGetStackHighWaterMark(NULL);
  Serial.print("Initial High Water Mark in BLE task: ");
  Serial.println(uxHighWaterMark);

  Serial.println("Starting NimBLE Server");

  // Initialize NimBLE device
  NimBLEDevice::init("NimBLE_Server");
  NimBLEDevice::setPower(ESP_PWR_LVL_P3); // Maximum transmit power for better range

  // Generate and print split MAC address values
  std::string macAddress = NimBLEDevice::getAddress().toString();
  macAddress.erase(std::remove(macAddress.begin(), macAddress.end(), ':'), macAddress.end());
  String macStr = macAddress.c_str();
  macStr.toUpperCase();

  macFirst = strtoul(("01" + macStr.substring(0, 6)).c_str(), nullptr, 16);
  macSecond = strtoul(("02" + macStr.substring(6)).c_str(), nullptr, 16);

  Serial.printf("Part 1: 0x%08X\n", macFirst);
  Serial.printf("Part 2: 0x%08X\n", macSecond);

  // Create BLE server and set callbacks
  pServer = NimBLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  // Create BLE service
  pService = pServer->createService(serviceUUID);

  // Create BLE characteristic
  pCharacteristic = pService->createCharacteristic(
                      characteristicUUID,
                      NIMBLE_PROPERTY::READ |
                      NIMBLE_PROPERTY::WRITE |
                      NIMBLE_PROPERTY::NOTIFY
                    );
  pCharacteristic->setCallbacks(new MyCharacteristicCallbacks());

  // Start the service
  pService->start();

  // Configure and start advertising
  NimBLEAdvertising *pAdvertising = NimBLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(serviceUUID);
  pAdvertising->setScanResponse(true);  // Include scan response packet
  pAdvertising->setMinPreferred(0x06); // For iPhone compatibility
  pAdvertising->setMinPreferred(0x12);
  // Set the advertising interval
  //    pAdvertising->setInterval(160); // Advertising interval of 100 ms (160 x 0.625 ms)

  // Set the advertising interval using parameters
  //    pAdvertising->setAdvertisementInterval(100); // Interval in milliseconds
  NimBLEDevice::startAdvertising();

  Serial.println("BLE Server is ready and waiting for connections...");

  // Measure stack usage after setup
  uxHighWaterMark = uxTaskGetStackHighWaterMark(NULL);
  Serial.print("Final High Water Mark in BLE task: ");
  Serial.println(uxHighWaterMark);

  // Clean up and delete this task
  vTaskDelete(NULL);
}

void sendColorData(char type, int r, int g, int b) {
  char colorString[12];  // Sufficient size to store "X_T000000\0"
  sprintf(colorString, "X_%c%03d%03d%03d", type, r, g, b);

  Serial.println(colorString);
  sendDataToClient(colorString);
}

#endif //BLE_H
