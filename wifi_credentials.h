// wifi_credentials.h
#include <WiFi.h>
//#include <WebSocketsClient_Generic.h>
#include <SocketIOclient_Generic.h>

#ifndef WIFI_CREDENTIALS_H
#define WIFI_CREDENTIALS_H

const char* SSID = "lasertag";
const char* PASSWORD = "tooobvious";
SocketIOclient socketIO;

// Define server port
const uint16_t SERVER_PORT = 8000;
IPAddress serverIP(0, 0, 0, 0);

//IPAddress staticIP(192, 168, 0, ip); // Your desired static IP address
//IPAddress gateway(192, 168, 0, 1);     // Your router's IP address
//IPAddress subnet(255, 255, 255, 0);    // Subnet mask


//const char* SSID = "Muskan";
 //const char* PASSWORD = "1234567990";

// const char* SSID = "iPhone";
// const char* PASSWORD = "qwer1234";

//const char* SSID = "dlink-3B28";
//const char* PASSWORD = "gmrmw86814";

#endif
