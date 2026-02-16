#include <WiFi.h>
#include "driver/rmt.h"
#include <IRRecv.h>
#include <IRSend.h>
#include <ArduinoJson.h>

unsigned long lastConnectAttempt = 0;
const unsigned long connectInterval = 3000; // 3 seconds
bool deviceRegistered = false;
volatile bool wifiReadyForEspNow = false;
bool espNowInitialized = false;

#include "esp_wifi.h"
#include "laser_voltage_d.h"
//#include "neopixel.h"
#include "wifi_credentials.h"
#include "server_credentials.h"
#include "rtosTask.h"
#include "espnow_transport.h"

IRRecv backReceiver(RMT_CHANNEL_7);
IRSend irsend(RMT_CHANNEL_3);

uint32_t transmit_data(String ID, String gunID, String damage) {
  String hexString = "0xA" + ID + gunID + damage;
  // Convert the hex string to uint16_t
  uint32_t result = strtoul(hexString.c_str(), NULL, 16);
  return result;
}

// To handle the FIRE button press
void handleFireButton() {

  String stringDamage = String(TAGGER.damage, DEC);                                     // Convert integer to string
  stringDamage = String("000").substring(0, 3 - stringDamage.length()) + stringDamage;  // Add leading zeros
  //  for(int i =0; i<2; i++){
  unsigned long startTime = millis();  // Record start time for timeout

  while (fireFlag) {
    // Send IR data once per loop iteration
    //    fire_leds(1,r,g,b);
    irsend.send(transmit_data(team_ID, deviceId, stringDamage));

    // Optional: add a small delay to prevent rapid, continuous sends
    //    delay(10);

    // Check for timeout after a certain duration (e.g., 500 ms)
    if (millis() - startTime > 200) {
      Serial.println("Timeout reached in handleFireButton");
      break;  // Exit loop if timeout occurs
    }
  }


  //  Serial.println("transmited_data: ");
  //  Serial.println(transmit_data(team_ID, TAGGER_ID, stringDamage), HEX);

  //  Serial.println("[handleFireButton] Ammos left " + String(ammosLeft));
  //  if ( AutoReload == 1) {
  //    handleReloadButton();
  //    AutoReload = 0;
  //  }
}

// To handle the RELOAD button press
void handleReloadButton() {
  TAGGER.state = false;
  ammosLeft = TAGGER.ammos;
  bulletBar(BULLETS_BAR_X, BULLETS_BAR_Y, BULLETS_BAR_WIDTH, BULLETS_BAR_HEIGHT, ammosLeft);  // Bullets bar
  TAGGER.state = true;

  //  Serial.println("[handleReloadButton] Tagger is reloaded! Ammos = " + String(ammosLeft));
}

void updateDeadFunc() {
  if (!isDead) return;
  digitalWrite(laser, LOW);
  unsigned long currentMillis = millis();
  // Blink LED and countdown together
  if (currentMillis - lastBlinkTime >= 250) {
    lastBlinkTime = currentMillis;
    // Blink LEDs
    if (ledOn) {
      strip1.fill(strip1.Color(0, 0, 0));  // Turn off LEDs
      ledOn = false;
    } else {
      strip1.setPixelColor(0, strip1.Color(GAME.deathR, GAME.deathG, GAME.deathB));  // Turn on dim white LED
      ledOn = true;
    }
    strip1.show();
    // Update countdown every 4th blink (1 second)
    if (blinkCount % 4 == 0) {
      tft.fillRect((tft.width() - 30) / 2, (tft.height() - 15) / 2, 30, 21, ST77XX_BLACK);
      tft.setCursor((tft.width() - 15) / 2, (tft.height() - 15) / 2);
      tft.setTextSize(3);
      tft.print(countdown);
      countdown--;
    }
    blinkCount++;
  }
  // End revive process when countdown reaches zero
  if (countdown < 0) {
    isDead = false;
    strip1.fill(strip1.Color(0, 0, 0));
    strip1.show();
    // sendDataToClient("G_dead_end");
    // Update display and player state
    state_queue(PLAYER.name, PLAYER_NAME_Y, PLAYER_NAME_WIDTH, r, g, b);
    currHealth = PLAYER.maxHealth;
    if (GAME.state == "running") {
      healthBar(HEALTH_BAR_X, HEALTH_BAR_Y, HEALTH_BAR_WIDTH, HEALTH_BAR_HEIGHT, currHealth);
    }
    printRankAndScore(PLAYER.rank, String(PLAYER.score), HEALTH_BAR_X + HEALTH_BAR_WIDTH + 4, 55, BULLETS_BAR_X - HEALTH_BAR_X - HEALTH_BAR_WIDTH - 10);
    displayHealth(currHealth, r, g, b);
    TAGGER.state = true;
    reviveFlag = false;
    loopFlag = true;
  }
  if (!(GAME.state == "running")) {
    reviveFlag = false;
    return;
  }
}

// To handle the HIT event on the defender side
void handleHit(String id, String teamId, int damage, String flag) {

  Serial.println("[handleHit] AttackerId: " + id + " Team: " + teamId + " Damage: " + damage);

  // // Sample data of attacker
  String attackerTaggerId = id;  // Convert the tagger id to string
  int healthDamage = damage;
  String attackerTeamId = teamId;  // It can be null in solo deathmatch (or default: red)
  if (isDead) return;
  // Hit occurred
  if ((GAME.mode == "solo deathmatch" && deviceId != attackerTaggerId) || modeFlag || (team_ID != attackerTeamId && deviceId != attackerTaggerId)) {
    //    (GAME.mode == "solo deathmatch" && deviceId != attackerTaggerId)
    // Blink the white LED once or twice
    //    vest_animation(r,g,b);
    //    TAGGER.state = false;
    Serial.println("Hello");
    hitflag = true;
    currHealth -= healthDamage;
    if (flag == "1") {
      Serial.println("Sending L_hit to receiver");
      sendDataToClient("L_hit" + String(currHealth));
    } else if (flag == "2") {
      analogWrite(Vib0, 60);
      sendDataToClient("F_hit" + String(currHealth));
    } else if (flag == "3") {
      sendDataToClient("M_hit" + String(currHealth));
    }

    // Create a JSON object for hit data
    DynamicJsonDocument hitDoc(256);

    // Create event data
    hitDoc["eventType"] = "hit";
    JsonObject payload = hitDoc.createNestedObject("payload");

    payload["attackerId"] = attackerTaggerId;
    payload["defenderId"] = deviceId;

    // Emit hit data to the server
    emitEvents("gameManager", hitDoc.as<JsonObject>());
    vest_light(r, g, b, 1);
    analogWrite(Vib0, 0);
    hitflag = false;
    // Play hit sound

    // Vibrate the tagger

    // Update the health
    if (currHealth < 0) {
      currHealth = 0;
    }
    if (GAME.state == "running") {
      healthBar(HEALTH_BAR_X, HEALTH_BAR_Y, HEALTH_BAR_WIDTH, HEALTH_BAR_HEIGHT, currHealth);  //...............updTATE health................
    }
    displayHealth(currHealth, r, g, b);
    //    TAGGER.state = true;
    if (currHealth <= 0) {  // Player died
      // Deactivate the tagger
      hurt_flag = true;
      reviveFlag = true;
      int16_t x1, y1;
      uint16_t textWidth, textHeight;
      isDead = true;             // Activate dead_func
      blinkCount = 0;            // Reset blink counter
      countdown = 5;             // Reset countdown
      lastBlinkTime = millis();  // Initialize timing
      lastCountdownTime = millis();
      hitflag = true;
      TAGGER.state = false;
      sendDataToClient("G_dead");
      //      dead_func(255, 255, 255, "Reviving", 5000);
      // Display "Reviving in" message
      tft.fillScreen(ST77XX_BLACK);
      tft.setTextColor(ST77XX_WHITE);
      tft.setTextSize(2);
      tft.setCursor(10, 10);  // Adjust text position
      tft.print("Reviving");
      tft.fillCircle(tft.width() / 2, 85, 45, ST7735_GREEN);
      // Draw outer circle
      tft.fillCircle(tft.width() / 2, 85, 41, ST7735_BLACK);
      // Update the dead function (non-blocking)
      updateDeadFunc();
      hitflag = false;
      //      counter_r("Reviving", PLAYER.respawnTime);
    }
    dataReceived = false;
    //  vest_animation(r,g,b);
  } else {
    sendDataToClient("H_invalidhit");
    Serial.println("[handleHit] Hit data is not valid!");
    dataReceived = false;
  }
}

void deep_sleep() {
  currTime = millis();
  if (digitalRead(hTrig) == HIGH && GAME.state == "idle") {
    unsigned long duration = (currTime - switchHighTime);
    // Serial.println(duration);
    if (currTime - switchHighTime >= deepsleepTimer) {
      switchHighTime = currTime;

      Serial.println("Going to sleep now for 30 seconds");
      tft.fillScreen(ST77XX_BLACK);
      strip1.fill(strip1.Color(0, 0, 0));
      strip2.fill(strip2.Color(0, 0, 0));
      strip3.fill(strip3.Color(0, 0, 0));
      strip1.show();
      strip2.show();
      strip3.show();  // 30 seconds in microseconds
      esp_deep_sleep_start();
    }
  }
  esp_sleep_enable_ext0_wakeup(GPIO_NUM_16, 0);  //1 = High, 0 = Low
  if (digitalRead(hTrig) == LOW) {
    switchHighTime = currTime;
  }
}

void wakeup() {
  esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();
  Serial.print("Woke up from deep sleep, wakeup reason: ");
  Serial.println(wakeup_reason);
  battery();
  unsigned long startTime = millis();
  unsigned long currentTime;

  while (millis() - startTime < 30000) {
    currentTime = millis();
    if ((currentTime - startTime) % 1000 < 500) {
      for (int i = 0; i < strip1.numPixels(); i++) {
        strip1.setPixelColor(i, strip1.Color(255, 0, 0));
      }
      for (int i = 0; i < strip3.numPixels(); i++) {
        strip3.setPixelColor(i, strip3.Color(255, 0, 0));
      }
      strip1.show();
      strip3.show();
    } else {
      strip1.clear();
      strip3.clear();
      strip1.show();
      strip3.show();
    }
    if (digitalRead(hTrig) == LOW) {
      switchHighTime = currTime;
      break;
    }
  }

  strip1.fill(strip1.Color(0, 0, 0));
  strip3.fill(strip1.Color(0, 0, 0));
  strip1.show();
  strip3.show();
  Serial.println("1");
  esp_sleep_enable_timer_wakeup(30000000);
  esp_deep_sleep_start();
}

const char* get_reset_reason_str(esp_reset_reason_t reason) {
  switch (reason) {
    case ESP_RST_UNKNOWN: return "Unknown reset reason";
    case ESP_RST_POWERON: return "Power-on reset";
    case ESP_RST_EXT: return "External reset (N/A for ESP32)";
    case ESP_RST_PANIC: return "Guru Meditation Error";
    case ESP_RST_INT_WDT: return "Interrupt watchdog reset";
    case ESP_RST_TASK_WDT: return "Task watchdog reset";
    case ESP_RST_WDT: return "Other watchdog reset";
    case ESP_RST_DEEPSLEEP: return "Deep sleep reset";
    //        case RTC_SW_CPU_RST: return "OTA Update reset";
    default: return "Unknown reset reason";
  }
}

int calibrateTouchThreshold(uint8_t touchPin, int offset = 10000, int samples = 100) {
  long sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += touchRead(touchPin);
    delay(10); // small delay between readings
  }
  int average = sum / samples;
  int threshold = average + offset;

  Serial.print("Calibrated average touch value: ");
  Serial.println(average);
  Serial.print("Calculated touch threshold: ");
  Serial.println(threshold);

  return threshold;
}

void setup() {
  Serial.begin(115200);
  hspi.begin(TFT_SCK, -1, TFT_MOSI, TFT_CS);  // MISO set to -1 since it's not used
  setCpuFrequencyMhz(240);
  tft.initR(INITR_BLACKTAB);
  tft.setSPISpeed(40000000);  // Set SPI clock to 40 MHz
  tft.fillScreen(ST77XX_BLACK);
  tft.setRotation(4);
  delay(1000);

  // Set WebSocket log level
  //  esp_log_level_set("*", ESP_LOG_VERBOSE);
  heap_caps_check_integrity_all(true);
  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0 || reset_counter < 1) {
    xTaskCreatePinnedToCore(
      setupWiFi,  /* Function to implement the task */
      "WiFiTask", /* Name of the task */
      5120,       /* Stack size in words */
      NULL,       /* Task input parameter */
      2,          /* Priority of the task */
      NULL,       /* Task handle. */
      1);         /* Core where the task should run */

    //     Create a task for BLE setup on core 1
    xTaskCreatePinnedToCore(
      setupBLE,  /* Function to implement the task */
      "BLETask", /* Name of the task */
      4096,      /* Stack size in words */
      NULL,      /* Task input parameter */
      2,         /* Priority of the task */
      NULL,      /* Task handle. */
      0);        /* Core where the task should run */
  }
  NimBLEDevice::setPower(ESP_PWR_LVL_P9);
  strip1.begin();
  strip2.begin();
  strip3.begin();
  strip1.show();
  strip2.show();
  strip3.show();
  setup2();
  batteryFlag = true;
  backReceiver.start(backRxPin);
  //  backReceiver.setPreferred("NEC");
  Serial.println("2");
  while (!Serial) {
    ;
  }
  PLAYER.rank = "00";
  pinMode(Vib0, OUTPUT);
  pinMode(15, OUTPUT);
  pinMode(laser, OUTPUT);
  pinMode(Trig, INPUT_PULLUP);
  pinMode(hTrig, INPUT_PULLUP);
  analogReadResolution(12);
  analogWrite(Vib0, 0);
  //  playFLAC(future,future_len);
  irsend.start(TxPin, "NEC");
  String sendId = "A_" + deviceId;
  sendDataToClient(sendId);
  delay(2000);
  //  playMP3("/reload.mp3");
  esp_sleep_enable_ext0_wakeup(GPIO_NUM_16, 0);
  reset_counter++;
  Serial.print("Reset count: ");
  Serial.println(reset_counter);
  Serial.println(GAME.state);
  // Check if waking up from deep sleep
  //  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER) {
  //    wakeup();
  //  }
  setup_battery();
  battery();
  ALL_ON();
  Serial.println("Out of setup");
  Serial.printf("Core 0 Free Heap: %d bytes\n", ESP.getFreeHeap());
  Serial.printf("Core 1 Free Heap: %d bytes\n", heap_caps_get_free_size(MALLOC_CAP_8BIT));
  //  touchThreshold = calibrateTouchThreshold(T2, 10000, 100);
}
void ALL_ON() {
  strip1.fill(strip1.Color(0, 127, 0));
  strip2.fill(strip2.Color(0, 127, 0));
  strip3.fill(strip3.Color(0, 127, 0));
  strip1.show();
  strip2.show();
  strip3.show();
  delay(250);
  strip1.clear();
  strip2.clear();
  strip3.clear();
  strip1.show();
  strip2.show();
  strip3.show();
  analogWrite(Vib0, 127);
  digitalWrite(15, HIGH);
  digitalWrite(laser, HIGH);
  delay(100);
  digitalWrite(15, LOW);
  digitalWrite(laser, LOW);
  analogWrite(Vib0, 0);
  delay(100);
  playMP3("/reload.mp3");
  //  irsend.send(0xEFEFEFEF);
  delay(10);
}


bool nonBlockingDelay(unsigned long delayTime, unsigned long& lastTime) {
  unsigned long currentTime = millis();
  if (currentTime - lastTime >= delayTime) {
    lastTime = currentTime;  // Update the last time
    return true;             // Delay has elapsed
  }
  return false;  // Delay not yet elapsed
}


void loop() {
  //  Serial.println(GAME.state);
  if (wifiReadyForEspNow && !espNowInitialized) {

    uint8_t wifiChannel = WiFi.channel();

    Serial.print("Router Channel: ");
    Serial.println(wifiChannel);

    esp_wifi_set_channel(wifiChannel, WIFI_SECOND_CHAN_NONE);

    if (esp_now_init() == ESP_OK) {
      Serial.println("ESP-NOW Init Success");
      esp_now_register_recv_cb(onDataRecv);
      // ADD BROADCAST PEER HERE
      uint8_t broadcastAddress[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

      esp_now_peer_info_t peerInfo = {};
      memcpy(peerInfo.peer_addr, broadcastAddress, 6);
      peerInfo.channel = 0;
      peerInfo.encrypt = false;

      esp_now_add_peer(&peerInfo);
      espNowInitialized = true;
      esp_now_register_send_cb(onDataSent);
    } else {
      Serial.println("ESP-NOW Init Failed");
    }
  }

  if (!deviceRegistered) {

    if (millis() - lastConnectAttempt > connectInterval) {

      Serial.println("Broadcasting device.connect...");
      taggerResponseEvent();

      lastConnectAttempt = millis();
    }
  }
  checkWiFiConnection();
  //  socketIO.loop();  // SOCKET LOOP
  battery();
  //  deep_sleep();
  // Add this in your server's loop
  if (!NimBLEDevice::getAdvertising()->isAdvertising()) {
    Serial.println("Warning: Advertising stopped! Restarting...");
    NimBLEDevice::startAdvertising();
  }
  if (!stealthFlag && millis() - stealthModeStartTime >= 5000) {
    Serial.print("Current millis in stealth mode: ");
    Serial.println(millis());
    sendDataToClient("S_stealth0");
    stealthFlag = true;
    Serial.println("[handleEvents] STEALTH MODE DEACTIVATED");
  }
  updateDeadFunc();
  //  backReceiver.clearBuffer();
  if (send_Cli == true) {
    NimBLEDevice::setPower(ESP_PWR_LVL_P9);
    String gameState = "E_" + GAME.state;
    sendDataToClient(gameState);
    String teamId = "B_" + team_ID;
    sendDataToClient(teamId);
    String gameMode = "D_" + GAME.mode;
    sendDataToClient(gameMode);
    String MaxHealth = "C_" + String(PLAYER.maxHealth);
    sendDataToClient(MaxHealth);
    String sendId = "A_" + deviceId;
    sendDataToClient(sendId);
    sendDataToClient("H_invalidhit");
    sendColorData('T', r, g, b);
    delay(10);
    sendColorData('P', GAME.playerR, GAME.playerG, GAME.playerB);
    delay(10);
    sendColorData('D', GAME.deathR, GAME.deathG, GAME.deathB);
    send_Cli = false;
  }
  if (GAME.state == "idle") {
    if (loopFlag) {
      //      GAME.state = "waiting";
      loopFlag = false;
      //      loopFlag = false;
      //      health_leds(128, 128, 128);
      //      Game_ON(128, 128, 128, 0);
      //      pairingFlag = true;
      //      strip2.clear();
      //      strip2.show();
      digitalWrite(laser, LOW);
      display_text(" Waiting    for Game");
      delay(1000);
    }
  } else if (GAME.state == "running") {
    int last_perc = averagePercentage;
    if (loopFlag && stealthFlag) {
      displayHealth(currHealth, r, g, b);
      strip1.clear();
      strip1.show();
      strip1.fill(strip1.Color(r, g, b));
      strip1.show();
      strip3.setPixelColor(6, strip3.Color(r, g, b));
      strip3.show();
      battery();
      signalAndbattery(ST77XX_GREEN, last_perc, deviceId);
      //        strip2.setPixelColor(0, strip1.Color(255, 0, 0));
      //        strip2.show();
      //        strip2.fill(strip2.Color(r, g, b));
      loopFlag = false;
    }
    if (!stealthFlag) {
      health_leds(0, 0, 0);
      strip1.clear();
      strip2.show();
      loopFlag = true;
    }

    if (TAGGER.state == true) {
      touchValue = touchRead(T2);
      //      Serial.print("touchThreshold: ");
      //      Serial.println(touchThreshold);
      //      Serial.print("touchValue: ");
      //      Serial.println(touchValue);
      if (touchValue > touchThreshold) {
        touchFlag = true;
        if (AutoReload == 1) {
          handleReloadButton();
          AutoReload = 0;
        }
        //      displayHealth(currHealth,r,g,b);
        if (digitalRead(hTrig) == 0) {
          digitalWrite(laser, HIGH);
          //          strip2.setPixelColor(0, strip1.Color(255, 0, 0));
          //          strip2.show();
          //           Serial.println("LASER ON");
        } else {
          digitalWrite(laser, LOW);
        }
        if (digitalRead(Trig) == 0 && !fireFlag) {
          // digitalWrite(laser, (TAGGER.gunName == "m16")? HIGH : LOW);
          unsigned long currentTime = millis();
          if (currentTime - lastDebounceTime >= debounceDelay) {
            fireFlag = true;
            lastDebounceTime = currentTime;
            handleFireButton();

            //             Serial.println("[running state] Fire button is pressed");
          }
        }
      }
      else {
        touchFlag = false;
        digitalWrite(laser, LOW);
      }
      String received_data;  // 0xA 01 05 050
      String recvFlag = "0";
      if (backReceiver.available()) {
        char* rcvGroup;
        uint32_t result = backReceiver.read(rcvGroup);
        //        Serial.printf("Back Received: %x\n", result);
        if (result) {
          receivedvalue = String(result, HEX);
          receivedvalue.toUpperCase();
          Serial.printf("Back Received: %x\n", result);
          received_data = receivedvalue;
          recvFlag = "2";
          dataReceived = true;
        }
        backReceiver.clearBuffer();
      }
      if (dataReceived) {
        String teamID = received_data.substring(1, 3);
        String taggerID = received_data.substring(3, 5);
        String damageStr = received_data.substring(5);
        Serial.print("teamID: ");
        Serial.println(teamID);

        Serial.print("taggerID: ");
        Serial.println(taggerID);

        Serial.print("damageStr: ");
        Serial.println(damageStr);

        // Check if teamID and taggerID are within valid ranges
        if ((teamID >= "00" && teamID <= "32") && ((taggerID >= "00" && taggerID <= "32") || taggerID == "D1" || taggerID == "D2" || taggerID == "A1" || taggerID == "A2") && taggerID != deviceId) {
          // Convert damage string to integer
          int damage = damageStr.toInt();
          Serial.print("damage: ");
          Serial.println(damage);

          // Check if damage is within valid range
          if (damage >= 0 && damage <= INT_MAX) {
            handleHit(taggerID, teamID, damage, recvFlag);
          } else {
          }
        } else {
          dataReceived = false;
        }
        backReceiver.Resume();
      }


      //      if (digitalRead(Reload)==0) {
      //        TAGGER.state = false;
      //        handleReloadButton();// need to see
      //      }
    }
  } else if (GAME.state == "pairing") {
    digitalWrite(laser, LOW);
    if (digitalRead(Trig) == 0) {
      if (trigCount == 0) {
        irsend.send(macFirst);
        trigCount = 1;
      } else if (trigCount == 1) {
        irsend.send(macSecond);
        trigCount = 0;
      }
    }
  } else if (GAME.state == "attraction" && loopFlag) {
    digitalWrite(laser, LOW);
    loopFlag = false;
    strip1.clear();
    strip1.show();
    strip2.clear();
    strip2.show();
    strip2.clear();
    strip2.show();
    // handle calibration state of tagger
    socket("Attraction !!!");

  }

  else if (GAME.state == "null" && loopFlag) {
    // handle calibration state of tagger
    loopFlag = false;
    strip1.clear();
    strip1.show();
    strip2.clear();
    strip2.show();
    strip2.clear();
    strip2.show();
  }

  else if (GAME.state == "loaded" && loopFlag) {
    loopFlag = false;
    strip1.fill(strip1.Color(GAME.playerR, GAME.playerG, GAME.playerB));
    strip1.show();
    reason_str = "laser-tag";
    delay(500);
    DynamicJsonDocument hitDoc(256);

    // Create event data
    hitDoc["battery"] = averagePercentage;

    emitEvents("device.update", hitDoc.as<JsonObject>());
    // Set tagger LEDs according to the Team Id
    serialPrint("info", "ESP loaded properly.");
    JsonObject payload = hitDoc.createNestedObject("vest");

    payload["macAddress"] = vID;
    payload["ipAddress"] = vIp;
    //    payload["battery"] = vBattery;
    // Emit hit data to the server
    emitEvents("device.update", hitDoc.as<JsonObject>());
    // Display player data on the taggerScreen
    digitalWrite(laser, LOW);
  }

  else if (GAME.state == "initiated") {
    touchFlag = true;
    //    fireFlag = false;
    //    Serial.println(".");
    if (AutoReload == 1) {
      handleReloadButton();
      AutoReload = 0;
    }
    //      displayHealth(currHealth,r,g,b);
    //     if (digitalRead(hTrig) == 0) {
    //       digitalWrite(laser, HIGH);
    //       //          strip2.setPixelColor(0, strip1.Color(255, 0, 0));
    //       //          strip2.show();
    //       //           Serial.println("LASER ON");
    //     } else {
    //       digitalWrite(laser, LOW);
    //     }
    //     if (digitalRead(Trig) == 0 && !fireFlag) {
    //       digitalWrite(laser, LOW);
    //       unsigned long currentTime = millis();
    //       if (currentTime - lastDebounceTime >= debounceDelay) {
    //         TAGGER.state = true;
    //         fireFlag = true;
    //         lastDebounceTime = currentTime;
    // //        handleFireButton();

    // //         Serial.println("[running state] Fire button is pressed");
    //       }
    //      TAGGER.state = false;
    // }
  }

  else if (GAME.state == "terminated" && loopFlag) {
    // handle paused state of tagger
    PLAYER = Player();  // Reinitialize Player object
    GAME = Game();      // Reinitialize Game object
    TAGGER = Tagger();  // Reinitialize Tagger object
    socket("terminated!");
    digitalWrite(laser, LOW);
    //loopFlag = false;
  }

  else if (GAME.state == "paused") {
    // handle paused state of tagger
    //socket("pause!");
    digitalWrite(laser, LOW);
    controlBrightness(41, r, g, b);
    loopFlag = false;
  }

  else if (GAME.state == "completed") {
    TAGGER.state = false;
    if (loopFlag) {
      loopFlag = false;
      //      completedFlag = true;
      digitalWrite(laser, LOW);
      //DISPLAY UPDATE
      signalAndbattery(ST77XX_GREEN, averagePercentage, deviceId);
      completed(PLAYER.gameStatus, PLAYER.name, PLAYER.rank, PLAYER.score, PLAYER_NAME_Y, PLAYER_NAME_WIDTH, r, g, b);

      //CLEARING NEOPIXELS
      strip1.clear();
      strip2.clear();
      strip3.clear();
      strip1.show();
      strip2.show();
      strip3.show();
      strip1.fill(strip1.Color(r, g, b));
      //      strip2.fill(strip2.Color(r, g, b));
      strip3.fill(strip3.Color(r, g, b));
      strip1.show();
      strip2.show();
      strip3.show();
    }
    //    if (digitalRead(Trig) == 0) {
    //      if (PLAYER.gameStatus == "YOU WON" && !issoundPlaying) {
    //        playMP3("/win.mp3");
    //      }
    //      else if (PLAYER.gameStatus == "YOU LOSE" && !issoundPlaying) {
    //        playMP3("/lost.mp3");
    //      }
    //    }
  }
  else if (GAME.state == "waiting" && loopFlag) {
    loopFlag = false;
    //    health_leds(128, 128, 128);
    //    Game_ON(128, 128, 128, 0);
    strip2.clear();
    strip2.show();
    strip1.clear();
    strip1.show();
    strip3.clear();
    strip3.show();
    digitalWrite(laser, LOW);
    //    display_text(" Waiting    for Game");
    delay(1000);
    PLAYER = Player();  // Reinitialize Player object
    GAME = Game();      // Reinitialize Game object
    TAGGER = Tagger();  // Reinitialize
    completedFlag = false;
  }
  backReceiver.clearBuffer();

  if (pairingFlag) {
    Serial.println("P received");
    if (digitalRead(Trig) == 0) {
      for (int i = 0; i <= 3; i++) {
        digitalWrite(laser, HIGH);
        irsend.send(macFirst);
        delay(500);
        irsend.send(macSecond);
        delay(500);
        Serial.println("Data sent");
        digitalWrite(laser, LOW);
      }
      pairingFlag = false;
    }
  }

  if (Serial.available() > 0) {
    // Read the incoming byte
    char receivedChar = Serial.read();

    // Check if the received character is 'P'
    if (receivedChar == 'P') {
      Serial.println("P received");
      if (digitalRead(hTrig) == 0) {
        irsend.send(macFirst);
        delay(100);
        irsend.send(macSecond);
        Serial.println("Data sent");
      }
    }

    else if (receivedChar == 'A') {
      *((int*)0) = 0;  // This will cause a Guru Meditation error
    }
  }
  //  backReceiver.clearBuffer();
}
