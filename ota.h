//#define _WEBSOCKETS_LOGLEVEL_ 3
//#define _SOCKETIOCLIENT_GENERIC_LOGLEVEL_ 3
//#define DEBUG_ESP_PORT Serial

#ifndef OTA_H
#define OTA_H

#define SIO_PING_INTERVAL 20000L  // Send ping every 10 seconds
#define SIO_PONG_TIMEOUT  30000L // Wait 50 seconds for pong response
#define SIO_DISCONNECT_TIMEOUT_COUNT  3// Disconnect after 3 failed pon
#include "wifi_credentials.h"

#include <WiFi.h> `
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <AsyncElegantOTA.h>

#include "BLE.h"

AsyncWebServer server(80);

String ipAddressStr;
void socketIOEvent(const socketIOmessageType_t& type, uint8_t* payload, const size_t& length);

// Global variable to track last reconnection attempt
unsigned long lastReconnectAttempt = 0;
const unsigned long RECONNECT_INTERVAL = 5000; // Try to reconnect every 5 seconds

void setupWiFi(void * parameter) {
  Serial.println("Starting Wifi Task");
  WiFi.mode(WIFI_STA);
  //    WiFi.config(staticIP, gateway, subnet);
  WiFi.setAutoReconnect(true);
  //  WiFi.persistent(true);

  WiFi.begin(SSID, PASSWORD);
  //  Serial.println("SSid pswd initalised");
  while (WiFi.status() != WL_CONNECTED) {
    //    Serial.println("Trying to connect");
    signalAndbattery(ST77XX_RED, averagePercentage, deviceId);
    if (GAME.state != "running") {
      display_text(" waiting    for Game");
    }
    delay(100);
  }

  signalAndbattery(ST77XX_GREEN, averagePercentage, deviceId);
  if (GAME.state != "running") {
    display_text(" waiting    for Game");
  }
  delay(250);
  ipAddressStr = WiFi.localIP().toString();
  // Print the IP address
  Serial.println();
  Serial.print("Connected with dynamic IP: --------------");
  Serial.println(ipAddressStr);
  display_text(ipAddressStr);
  delay(750);
  Serial.print("Resolving server IP address using mDNS: ");
  int lastDot = ipAddressStr.lastIndexOf('.');
  String serverIPStr = ipAddressStr.substring(0, lastDot) + ".90";
  wifiReadyForEspNow = true;
  // Convert back to IPAddress type
  serverIP.fromString(serverIPStr);
  Serial.print("Server IP resolved using mDNS: ");
  Serial.println(serverIP);

  socketIO.setReconnectInterval(100);
  socketIO.begin(serverIP, SERVER_PORT, "/socket.io/?EIO=4");
  //  socketIO.begin(serverIP, SERVER_PORT);
  Serial.print("Home Channel: ");
  Serial.println(WiFi.channel());
  socketIO.onEvent(socketIOEvent);
  Serial.println("HTTP server started");
  Serial.println("GAME.state in setup wifi: ");
  Serial.println(GAME.state);
  server.on("/", HTTP_GET, [](AsyncWebServerRequest * request) {
    request->send(200, "text/plain", "Hi! This is gun of TaggerID: ");
  });
  AsyncElegantOTA.begin(&server);
  server.begin();
  UBaseType_t uxHighWaterMark3;
  uxHighWaterMark3 = uxTaskGetStackHighWaterMark( NULL );
  wifisetup = true;
  // Don't delete the task
  vTaskSuspend(NULL); // Suspend instead of delete
}

bool checkWiFiConnection() {
  if (wifisetup && WiFi.status() != WL_CONNECTED) {
    unsigned long currentMillis = millis();
    if (currentMillis - previousMillis >= RECONNECT_INTERVAL) {
      previousMillis = currentMillis;
      Serial.println("WiFi lost! Attempting reconnect...");
      signalAndbattery(ST77XX_RED, averagePercentage, deviceId);
      if (GAME.state != "running") {
        display_text(" waiting    for Game");
      }
      // Start reconnecting
      WiFi.disconnect();
      delay(100);
      WiFi.begin(SSID, PASSWORD);

      unsigned long startAttemptTime = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 5000) {  // 5-second timeout
        delay(250);
      }

      if (WiFi.status() == WL_CONNECTED) {
        Serial.println("Reconnected to WiFi!");
        signalAndbattery(ST77XX_GREEN, averagePercentage, deviceId);
        // Reconnect socket if needed
        socketIO.begin(serverIP, SERVER_PORT, "/socket.io/?EIO=4&transport=websocket");
        return true;
      }

      Serial.println("Failed to reconnect.");
      return false;
    }
  }
  return true;
}

#endif // OTA_H
