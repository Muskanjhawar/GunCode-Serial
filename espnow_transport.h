#ifndef ESPNOW_TRANSPORT_H
#define ESPNOW_TRANSPORT_H

#include <esp_now.h>
#include <esp_wifi.h>

#define ESPNOW_CHANNEL 6
#define MAX_PACKET_SIZE 200

// HUB MAC (CHANGE THIS)
uint8_t broadcastAddress[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
uint8_t hubMac[6];
bool hubConnected = false;

void sendViaEspNow(String msg) {

  if (hubConnected) {
    esp_now_send(hubMac, (uint8_t*)msg.c_str(), msg.length());
  } else {
    esp_now_send(broadcastAddress, (uint8_t*)msg.c_str(), msg.length());
  }
}

typedef struct {
  uint16_t packetId;
  uint8_t totalChunks;
  uint8_t chunkIndex;
  uint16_t dataLength;
  char data[MAX_PACKET_SIZE];
} esp_packet_t;

String fullMessage = "";
uint16_t currentPacketId = 0;
uint8_t receivedChunks = 0;
uint8_t expectedChunks = 0;

//void processServerPayload(String json);  // your existing function

// =============================
// RECEIVE CALLBACK
// =============================
void onDataRecv(const uint8_t * mac, const uint8_t *incomingData, int len) {
  Serial.println("DEVICE RECEIVED PACKET");
  String msg = "";
  for (int i = 0; i < len; i++) msg += (char)incomingData[i];
  Serial.println(msg);
  if (!hubConnected) {

    memcpy(hubMac, mac, 6);

    esp_now_peer_info_t peerInfo = {};
    memcpy(peerInfo.peer_addr, hubMac, 6);
    peerInfo.channel = 0;
    peerInfo.encrypt = false;
    esp_now_add_peer(&peerInfo);

    hubConnected = true;

    Serial.println("Hub Registered!");
  }

  handleEvents((uint8_t*)msg.c_str(), msg.length());
}

// =============================
// INIT
// =============================
void setupESPNOW() {

  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);

  esp_wifi_set_ps(WIFI_PS_NONE);
//  esp_wifi_set_channel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW Init Failed");
    return;
  }

  esp_now_register_recv_cb(onDataRecv);

  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;
  esp_now_add_peer(&peerInfo);

  if (!esp_now_is_peer_exist(hubMac)) {
    esp_now_add_peer(&peerInfo);
  }
}

// =============================
// SEND SMALL JSON TO HUB
// =============================
void sendToHub(String json) {
  esp_now_send(hubMac, (uint8_t *)json.c_str(), json.length());
}

void onDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.print("Send Status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Success" : "Fail");
}

#endif
