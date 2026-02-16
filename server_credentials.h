#ifndef SERVER_CREDENTIALS_H
#define SERVER_CREDENTIALS_H


void playMP3(const char* fileName);
const char* get_reset_reason_str(esp_reset_reason_t reason);
void sendViaEspNow(String msg);

void emitEvents(const String& eventName, const JsonObject& eventData) {
  // Create a JSON document
  DynamicJsonDocument doc(1024);
  JsonArray array = doc.to<JsonArray>();

  // Add event name
  array.add(eventName);

  // Add event data if provided
  if (!eventData.isNull()) {
    array.add(eventData);
  }

  // Convert event data to JSON string
  String output;
  serializeJson(doc, output);

  // Send event
  socketIO.sendEVENT(output);

  //  Serial.print("Event emitted: ");
  //  Serial.println(output);
}

void serialPrint(String level, String msg) {
  // Create a JSON object for log data
  DynamicJsonDocument logData(256);
  JsonObject message = logData.to<JsonObject>();

  message["deviceId"] = deviceId;  // Set your actual device ID here
  message["level"] = level;        // You can change this to "info", "warn", etc., if needed
  message["payload"] = msg;        // The actual log message

  // Emit log data to the server
  emitEvents("logger", message);
}

void taggerResponseEvent() {
  // Create a JSON document
  DynamicJsonDocument doc(1024);
  JsonArray array = doc.to<JsonArray>();

  array.add("device.connect");

  // add payload (parameters) for the event
  JsonObject param1 = array.createNestedObject();
  param1["type"] = "gun";
  param1["battery"] = averagePercentage;

  // Convert IPAddress to string and add it to the JSON
  param1["ipAddress"] = ipAddressStr;
//  String bleAddress = BLEDevice::getAddress().toString().c_str();
  String bleAddress = WiFi.macAddress();
  param1["macAddress"] = bleAddress;
  // JSON to String (serialization)
  String output;
  serializeJson(doc, output);
  Serial.println(output);
  // Send event
  sendViaEspNow(output);
}

void handleGameManager(JsonVariant payload) {
  if (!payload.is<JsonObject>()) {
    Serial.println("[handleGameManager] Invalid payload format");
    return;
  }

  JsonObject obj = payload.as<JsonObject>();

  // Check for eventType first
  if (!obj.containsKey("eventType")) {
    Serial.println("[handleGameManager] Missing eventType");
    return;
  }

  String eventType = obj["eventType"].as<String>();
  Serial.print("[handleGameManager] eventType: ");
  Serial.println(eventType);
  if (eventType == "load") {
    Serial.println("[EventProcessor] Game Loaded");
    JsonObject gameData = obj["payload"]["game"];
    GAME.mode = gameData["name"].as<String>();
    GAME.state = gameData["status"].as<String>();
    String gameState = "E_" + GAME.state;
    sendDataToClient(gameState);
    GAME.duration = gameData["duration"].as<uint32_t>();
    GAME.timer = gameData["timer"].as<uint32_t>();
    Serial.printf("[handleGameManager] GAME.mode: %s | GAME.state: %s | GAME.duration: %lu |gameTimer: %lu \n", GAME.mode.c_str(), GAME.state.c_str(), GAME.duration, GAME.timer);
    String gameMode = "D_" + GAME.mode;
    sendDataToClient(gameMode);

    PLAYER.name = obj["payload"]["name"].as<String>();
    team_ID = obj["payload"]["team"].as<String>();
    Serial.printf("[handleGameManager] PLAYER.name: %s | team_ID: %s \n", PLAYER.name, team_ID);
    String teamId = "B_" + team_ID;
    sendDataToClient(teamId);

    PLAYER.characterName = obj["payload"]["character"]["name"].as<String>();
    PLAYER.maxHealth = obj["payload"]["character"]["health"].as<int>();
    PLAYER.respawnTime = obj["payload"]["character"]["respawnTime"].as<int>();
    PLAYER.magazines = obj["payload"]["character"]["magazines"].as<int>();
    Serial.printf("[handleGameManager] PLAYER.characterName: %s | PLAYER.maxHealth: %d PLAYER.respawnTime: %d | PLAYER.magazines: %d \n", PLAYER.characterName, PLAYER.maxHealth, PLAYER.respawnTime, PLAYER.magazines);
    String MaxHealth = "C_" + String(PLAYER.maxHealth);
    sendDataToClient(MaxHealth);

    JsonObject colorData = obj["payload"]["colors"];
    serializeJson(colorData, Serial);
    r = colorData["team"]["R"].as<int>();  // Player Color
    g = colorData["team"]["G"].as<int>();
    b = colorData["team"]["B"].as<int>();
    GAME.playerR = colorData["player"]["R"].as<int>();  // Team Color
    GAME.playerG = colorData["player"]["G"].as<int>();
    GAME.playerB = colorData["player"]["B"].as<int>();
    strip1.fill(strip1.Color(GAME.playerR, GAME.playerG, GAME.playerB));
    strip1.show();
    GAME.deathR = colorData["death"]["R"].as<int>();  // Death Color
    GAME.deathG = colorData["death"]["G"].as<int>();
    GAME.deathB = colorData["death"]["B"].as<int>();
    Serial.printf("[handleGameManager] game.playerColor.R: %d | game.playerColor.G: %d | game.playerColor.B: %d \n", r, g, b);
    Serial.printf("[handleGameManager] game.teamColor.R: %d | game.teamColor.G: %d | game.teamColor.B: %d \n", GAME.playerR, GAME.playerG, GAME.playerB);
    Serial.printf("[handleGameManager] game.deathColor.R: %d | game.deathColor.G: %d | game.deathColor.B: %d \n", GAME.deathR, GAME.deathG, GAME.deathB);
    sendColorData('T', r, g, b);
    delay(10);
    sendColorData('P', GAME.playerR, GAME.playerG, GAME.playerB);
    delay(10);
    sendColorData('D', GAME.deathR, GAME.deathG, GAME.deathB);
    JsonObject gunData = obj["payload"]["gun"];
    TAGGER.gunName = gunData["name"].as<String>();
    TAGGER.ammos = gunData["ammos"].as<int>();
    ammosLeft = TAGGER.ammos;
    TAGGER.reloadTime = gunData["reloadTime"].as<uint32_t>();
    TAGGER.damage = gunData["damage"].as<int>();
    TAGGER.shots = gunData["shots"].as<int>();
    TAGGER.state = true;

    Serial.printf("[handleGameManager] game.gunName: %s | game.ammos: %d | game.reloadTime: %d \n", TAGGER.gunName, TAGGER.ammos, TAGGER.reloadTime);
    Serial.printf("[handleGameManager] game.damage: %d | game.shots: %d \n", TAGGER.damage, TAGGER.shots);

    JsonObject statsData = obj["payload"]["stats"];
    currHealth = statsData["health"].as<int>();
    PLAYER.rank = statsData["rank"].as<int>();
    PLAYER.score = statsData["score"].as<int>();
    currDeaths = statsData["deaths"].as<int>();
    currKills = statsData["kills"].as<int>();
    //    touchThreshold = obj["payload"]["hardware"]["touchThreshold"].as<int>();
    Serial.print("[handlegameManager] touchThreshold: ");
    Serial.print(touchThreshold);
    strip3.fill(strip3.Color(r, g, b));
    strip3.show();
    loopFlag = true;
    bulletBar(BULLETS_BAR_X, BULLETS_BAR_Y, BULLETS_BAR_WIDTH, BULLETS_BAR_HEIGHT, TAGGER.ammos);
    // Tagger screen display - Response: Game data loaded!
    state_queue(PLAYER.name, PLAYER_NAME_Y, PLAYER_NAME_WIDTH, r, g, b);
    counterFlag = true;
    isDead = false;
  } else if (eventType == "status.update") {
    GAME.state = obj["payload"].as<String>();
    Serial.printf("[handleGameManager] updated GAME.state : %s\n", GAME.state);
    String gameState = "E_" + GAME.state;
    sendDataToClient(gameState);
    if (GAME.state == "idle") {
      switchHighTime = currTime;
      Serial.print("switchHighTime: ");
      Serial.println(switchHighTime);
      //      pairingFlag = true;
    } else if (GAME.state == "completed") {
      TAGGER.state == false;
      isDead = false;
    } else if (GAME.state == "load") {
      counterFlag = true;
      isDead = false;
      DynamicJsonDocument hitDoc(256);

      JsonObject payload = hitDoc.createNestedObject("vest");

      payload["macAddress"] = vID;
      payload["ipAddress"] = vIp;

      // Emit hit data to the server
      emitEvents("device.update", hitDoc.as<JsonObject>());
      counterFlag = true;
      isDead = false;
    } else if (GAME.state == "paused") {
      pauseFlag = true;
      TAGGER.state == false;
      isDead = false;
    } else if (GAME.state == "initiated") {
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
      //      strip2.show();
      strip3.show();
      isDead = false;
    } else if (GAME.state == "running") {
      pairingFlag = false;
      //      Serial.print("CounterFlag: ");
      //      Serial.println(counterFlag);
      if (counterFlag) {
        TAGGER.state = false;
        counter("Starts in", 5000);
        counterFlag = false;
        TAGGER.state = true;
        strip1.clear();
        strip2.clear();
        strip3.clear();
        strip1.show();
        strip2.show();
        strip3.show();
      }
      if (pauseFlag) {
        strip1.clear();
        strip2.clear();
        strip3.clear();
        strip1.show();
        strip2.show();
        strip3.show();
        displayHealth(currHealth, r, g, b);
        pauseFlag = false;
      }
      state_queue(PLAYER.name, PLAYER_NAME_Y, PLAYER_NAME_WIDTH, r, g, b);
    }
    loopFlag = true;
  } else if (eventType == "stats.update") {
    JsonObject payloadData = obj["payload"];
    currHealth = payloadData["health"].as<int>();
    PLAYER.rank = payloadData["rank"].as<int>();
    PLAYER.score = payloadData["score"].as<int>();
    currDeaths = payloadData["deaths"].as<int>();
    currKills = payloadData["kills"].as<int>();
    String statusFlag = payloadData["status"].as<String>();
    Serial.printf("[handleGameManager] Game.status %s \n", statusFlag);
    if (GAME.state == "running" && !isDead) {
      healthBar(HEALTH_BAR_X, HEALTH_BAR_Y, HEALTH_BAR_WIDTH, HEALTH_BAR_HEIGHT, currHealth);  //...............updTATE health................
      Serial.printf("Updating health with currHealth: %d\n", currHealth);
    }
    displayHealth(currHealth, r, g, b);
    if (statusFlag == "won") {
      PLAYER.gameStatus = "YOU WON";
      Serial.printf("[handleGameManager] Player game.status %s \n", PLAYER.gameStatus);
    } else if (statusFlag == "lose") {
      PLAYER.gameStatus = "YOU LOSE";
      Serial.printf("[handleGameManager] Player Game.status %s \n", PLAYER.gameStatus);
    }
    //    Serial.print("TAGGER.state");
    //    Serial.print(TAGGER.state);
    //    Serial.print("isDead");
    //    Serial.println(isDead);
    if (GAME.state == "completed") {
      signalAndbattery(ST77XX_GREEN, averagePercentage, deviceId);
      completed(PLAYER.gameStatus, PLAYER.name, PLAYER.rank, PLAYER.score, PLAYER_NAME_Y, PLAYER_NAME_WIDTH, r, g, b);
    }
    if (TAGGER.state == true && !isDead) {
      printRankAndScore(PLAYER.rank, String(PLAYER.score), HEALTH_BAR_X + HEALTH_BAR_WIDTH + 4, 55, BULLETS_BAR_X - HEALTH_BAR_X - HEALTH_BAR_WIDTH - 10);  // rank update
    }
  } else if (eventType == "gun.update") {
    JsonObject gunData = obj["payload"];
    TAGGER.gunName = gunData["name"].as<String>();
    TAGGER.ammos = gunData["ammos"].as<int>();
    ammosLeft = TAGGER.ammos;
    TAGGER.reloadTime = gunData["reloadTime"].as<uint32_t>();
    TAGGER.damage = gunData["damage"].as<int>();
    TAGGER.shots = gunData["shots"].as<int>();
    bulletBar(BULLETS_BAR_X, BULLETS_BAR_Y, BULLETS_BAR_WIDTH, BULLETS_BAR_HEIGHT, TAGGER.ammos);  // Bullets bar
  } else if (eventType == "hit") {
    JsonObject gunData = obj["payload"];
    bool deathFlag = obj["payload"]["death"].as<bool>();
    if (deathFlag && !isDead) {
      currHealth = 0;
      if (GAME.state == "running") {
        healthBar(HEALTH_BAR_X, HEALTH_BAR_Y, HEALTH_BAR_WIDTH, HEALTH_BAR_HEIGHT, currHealth);  //...............updTATE health................
      }
      displayHealth(currHealth, r, g, b);
      TAGGER.state = true;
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
    }
  } else if (eventType == "superPower.update") {
    String flag = obj["payload"].as<String>();
    if (flag == "stealth") {
      stealthModeStartTime = millis();
      stealthFlag = false;
      Serial.println("[handleEvents] STEALTH MODE ACTIVATED");
      delay(1);
      sendDataToClient("S_stealth1");
      for (int i = 0; i < 2; i++) {
        strip1.clear();
        strip2.clear();
        strip3.clear();
        strip1.show();
        strip2.show();
        strip3.show();
      }
      Serial.print("[handleEvents] stealthModeStartTime: ");
      Serial.println(stealthModeStartTime);
    } else if (flag == "none") {
      sendDataToClient("S_stealth0");
      stealthFlag = true;
    }
    //    hitsuccessFlag = obj["payload"]["success"].as<bool>();
    //    deathFlag = obj["payload"]["death"].as<bool>();
    //    Serial.printf("[handleGameManager] hitsuccessFlag: %d | deathFlag: %d \n", hitsuccessFlag, deathFlag);
    //    handleHit(hitsuccessFlag, deathFlag, recvFlag);
  }
}

// Handle events received from the server
void handleEvents(uint8_t* payload, const size_t& length) {
  // Deserialize JSON payload
  DynamicJsonDocument doc(2048);
  DeserializationError error = deserializeJson(doc, payload, length);

  // Check for parsing errors
  if (error) {
    return;
  }

  // To do: remove this debug message
  Serial.print("socket data");
  //  Serial.println(payload);

  // Get the event name from the payload
  String eventName;
  String channel = doc[0];
  Serial.println(channel);
  if (channel == "device.connect") {
    deviceId = doc[1]["deviceId"].as<String>();
    deviceRegistered = true;
    Serial.println("Device Registered Successfully!");
    Serial.print("[handleEvents] deviceId: ");
    Serial.println(deviceId);
    String sendId = "A_" + deviceId;
    sendDataToClient(sendId);
    DynamicJsonDocument hitDoc(256);

    JsonObject payload = hitDoc.createNestedObject("vest");

    payload["macAddress"] = vID;
    payload["ipAddress"] = vIp;
    payload["battery"] = vBattery;

    // Emit hit data to the server
    emitEvents("device.update", hitDoc.as<JsonObject>());
  }
  // Event to change the GAME.state of the tagger
  else if (channel == "gameManager") {
    handleGameManager(doc[1]);
    return;
  } else if (channel == "admin") {
    String eventType = doc[1]["eventType"].as<String>();
    String eventPayload = doc[1]["payload"].as<String>();

    Serial.print("[handleEvents] Event Type: ");
    Serial.println(eventType);

    Serial.print("[handleEvents] Event Payload: ");
    Serial.println(eventPayload);
    if (eventType == "pairing" && eventPayload == "on") {
      Serial.println("Pairing mode activated!");
      socket("Pairing mode activated!!");
      pairingFlag = true;
      playMP3("/pairing-mode.mp3");
      // Add your logic here
    }
  }
}

void hexdump(uint8_t* data, size_t length) {
  for (size_t i = 0; i < length; i++) {
    //    Serial.print(data[i], HEX);
    //    Serial.print(' ');
  }
  //  Serial.println("");
}

void socketIOEvent(const socketIOmessageType_t& type, uint8_t* payload, const size_t& length) {
  switch (type) {
    case sIOtype_DISCONNECT:
      //            Serial.print("GAME.state when gun disconnected : ");
      //            Serial.println(GAME.state);
      //      display_text("Connecting to server");
      //        GAME.state="null";
      loopFlag = true;
      battery();
      //      logSystemHealth();
      if (GAME.state != "running") {
        socket(" waiting    for Game");
      } else if (GAME.state == "running") {
        signalAndbattery(ST77XX_YELLOW, averagePercentage, deviceId);
        //        socket("Connecting to server");
      }
      break;

    case sIOtype_CONNECT:
      {
        Serial.print("[IOc] Connected to url: ");
        //              Serial.println((char*)payload);
        battery();
        if (GAME.state != "running") {
          socket("Connected to server");
        }
        socketIO.send(sIOtype_CONNECT, "/");
        // Emiting tagger data from connection-response event
        taggerResponseEvent();

        if (GAME.state != "running") {
          esp_reset_reason_t reason = esp_reset_reason();
          reason_str = get_reset_reason_str(reason);
          // socket(reason_str);
          serialPrint("info", reason_str);
          //        socket("Connecting to server");
        } else {
          // socket(reason_str);
          serialPrint("info", "ESP Stable disconnect from server.");
        }
        //      serialPrint(battery());
        reason_str = "";
        GAME.state = "idle";
        //      currTime = millis();
        switchHighTime = currTime;
        Serial.println("GAME.state in CONNECT: ");
        Serial.println(GAME.state);
        break;
      }
    case sIOtype_EVENT:
      //      Serial.print("[IOc] Get event: ");
      //      Serial.println((char*)payload);
      handleEvents(payload, length);
      //      Serial.print("Socket Event");
      break;

    case sIOtype_ACK:
      //      Serial.print("[IOc] Get ack: ");
      //      Serial.println(length);
      hexdump(payload, length);
      break;

    case sIOtype_ERROR:
      //      Serial.print("[IOc] Get error: ");
      //      Serial.println(length);
      hexdump(payload, length);
      break;
    case sIOtype_PING:
      Serial.println("[SocketIO] Ping received.");
      break;
    case sIOtype_PONG:
      Serial.println("[SocketIO] Pong received.");
      break;
    default:
      break;
  }
}
#endif  // SERVER_CREDENTIALS_H
