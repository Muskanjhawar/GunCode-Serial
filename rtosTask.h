#ifndef RTOSTASK_H
#define RTOSTASK_H

#include <SPIFFS.h>
#include "AudioFileSourceSPIFFS.h"
#include "AudioFileSourceID3.h"
#include "AudioGeneratorMP3.h"
#include "AudioFileSourceBuffer.h"
#include <AudioOutputI2S.h>

// FreeRTOS libraries for ESP32
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_task_wdt.h"

#define I2S_DMA_BUF_COUNT 8
#define I2S_DMA_BUF_LEN 256

#define LRC 1
#define BCLK 3
#define DIN 7

// Function prototypes
void soundTask(void *pvParameters);
void lightTask(void *pvParameters);
void neoTask(void *pvParameters);
void socketIOTask(void *pvParameters);
//void neoTask1(void *pvParameters);

// Task handles
TaskHandle_t soundTaskHandle;
TaskHandle_t lightTaskHandle;
TaskHandle_t neoTaskHandle;
TaskHandle_t socketIOTaskHandle = NULL;
//TaskHandle_t neoTask1Handle;
// Semaphore to synchronize tasks
SemaphoreHandle_t triggerSemaphore;
SemaphoreHandle_t triggerSemaphore1;
// Audio objects
AudioGeneratorMP3 *mp3;
AudioFileSourceSPIFFS *file;
AudioOutputI2S *out;
AudioFileSourceID3 *id3;

void checkHeap(const char *msg) {
  Serial.print(msg);
  Serial.print(" Free heap: ");
  Serial.println(esp_get_free_heap_size());
}

void MDCallback(void *cbData, const char *type, bool isUnicode, const char *string) {
  (void)cbData;
  Serial.printf("ID3 callback for: %s = '", type);

  if (isUnicode) {
    string += 2;
  }

  while (*string) {
    char a = *(string++);
    if (isUnicode) {
      string++;
    }
    Serial.printf("%c", a);
  }
  Serial.printf("'\n");
  Serial.flush();
}

void setup2() {
  // Create semaphore
  triggerSemaphore = xSemaphoreCreateBinary();
  triggerSemaphore1 = xSemaphoreCreateBinary();
  if (triggerSemaphore1 == NULL) {
    Serial.println("ERROR: Failed to create triggerSemaphore1");
  }
  if (triggerSemaphore == NULL) {
    Serial.println("ERROR: Failed to create triggerSemaphore1");
  }
  // Allocate memory for task stacks
  //const size_t soundTaskStackSize = 5000;

  // Create FreeRTOS tasks
  xTaskCreatePinnedToCore(soundTask, "SoundTask", 4096, NULL, 1, &soundTaskHandle, tskNO_AFFINITY);
  xTaskCreatePinnedToCore(lightTask, "LightTask", 2048, NULL, 1, &lightTaskHandle, 1);
  xTaskCreatePinnedToCore(neoTask, "NeoTask", 2048, NULL, 1, &neoTaskHandle, 1);
  // Create Socket.IO task with 8K stack size, priority 2
  xTaskCreatePinnedToCore(
    socketIOTask,          // Task function
    "socketIOTask",        // Task name
    4096,                  // Stack size (bytes)
    NULL,                  // Parameter
    2,                     // Priority (0-24, higher means higher priority)
    &socketIOTaskHandle,   // Task handle
    1                      // Core (0 or 1)
  );
  //   xTaskCreatePinnedToCore(neoTask1, "NeoTask1",2048, NULL, 1, &neoTaskHandle,1);

  checkHeap("After creating tasks");
  // Start the scheduler

  if (!SPIFFS.begin(true)) {
    Serial.println("An error has occurred while mounting SPIFFS");
    return;
  }

  Serial.printf("Sample MP3 playback begins...\n");
  audioLogger = &Serial;
  out = new AudioOutputI2S();
  out->SetPinout(BCLK, LRC, DIN);
  out->SetGain(1.0);    // Set the volume level (0.0 to 1.0) - Adjust if necessary
  out->SetRate(44100);  // Ensure the sample rate matches your MP3 file
  if (!out) {
    Serial.println("ERROR: Unable to create AudioOutputI2S");
  }
}

void playMP3(const char *fileName) {
  if (fileName == nullptr || strlen(fileName) == 0) {
    Serial.println("ERROR: Invalid file name provided");
    return;
  }

  AudioFileSourceSPIFFS *file = nullptr;
  AudioFileSourceBuffer *buff = nullptr;
  AudioFileSourceID3 *id3 = nullptr;
  AudioGeneratorMP3 *mp3 = nullptr;

  try {
    file = new AudioFileSourceSPIFFS(fileName);
    if (!file || !file->isOpen()) {
      Serial.printf("ERROR: Failed to open file: %s\n", fileName);
      if (file) delete file;
      return;
    }

    // ✅ wrap SPIFFS with a buffer
    buff = new AudioFileSourceBuffer(file, 16384);

    // ✅ wrap buffered source with ID3 parser
    id3 = new AudioFileSourceID3(buff);
    id3->RegisterMetadataCB(MDCallback, (void *)"ID3TAG");

    mp3 = new AudioGeneratorMP3();
    if (!mp3->begin(id3, out)) {
      Serial.printf("ERROR: Failed to start MP3 playback for file: %s\n", fileName);
      delete mp3;
      delete id3;
      delete buff;
      delete file;
      return;
    }

    while (mp3->isRunning()) {
      if (!mp3->loop()) {
        mp3->stop();
      }
      esp_task_wdt_reset();
      delay(1);  // let other tasks run
    }
  } catch (...) {
    Serial.println("ERROR: Exception occurred during MP3 playback");
  }

  // cleanup
  if (mp3) { mp3->stop(); delete mp3; }
  if (id3) delete id3;
  if (buff) delete buff;
  if (file) delete file;

  Serial.printf("Free heap after playing: %d bytes\n", ESP.getFreeHeap());
}


void soundTask(void *pvParameters) {
  UBaseType_t uxHighWaterMark0;
  uxHighWaterMark0 = uxTaskGetStackHighWaterMark(NULL);
  Serial.print("Before execution High Water Mark in soundTask task: ");
  Serial.println(uxHighWaterMark0);
  while (1) {

    if (digitalRead(Trig) == LOW && fireFlag == true && TAGGER.state && touchFlag)  //..
    {
      Serial.println("yeppppp");
      // Trigger button is pressed
      xSemaphoreGive(triggerSemaphore1);  // Signal the trigger semaphore
      xSemaphoreGive(triggerSemaphore);  // Signal the trigger semaphore
      // Play gun fire sound
      Serial.println(TAGGER.gunName);
      //        neoFire = true;
      if (TAGGER.gunName == "pistol") {
        issoundPlaying = true;
        playMP3("/pistol.mp3");
      } else if (TAGGER.gunName == "m16") {
        issoundPlaying = true;
        playMP3("/machine-gun.mp3");
      } else if (TAGGER.gunName == "photon") {
        issoundPlaying = true;
        playMP3("/laser-gun.mp3");
        Serial.println("laser-gun");
        //           playFLAC(future,future_len); // Play sound
        //delay(1000);
      }
      // Add a delay to prevent the task from running indefinitely
      ammosLeft--;
      if (!isDead && TAGGER.state == true) {
        bulletBar(BULLETS_BAR_X, BULLETS_BAR_Y, BULLETS_BAR_WIDTH, BULLETS_BAR_HEIGHT, ammosLeft);  // Bullets bar
      }
      Serial.println("breaking in Sound Task");
      fireFlag = false;
      if (ammosLeft == 0) {
        AutoReload = 1;
        issoundPlaying = true;
        playMP3("/reload.mp3");
      }
    }
    if (currHealth == 0 && GAME.state == "running" && hurt_flag == true) {
      issoundPlaying = true;
      playMP3("/hurt.mp3");
      hurt_flag = false;
    }

//    if (GAME.state == "completed" && PLAYER.gameStatus == "YOU WON" && !completedFlag) {
//      //  Serial.println("winnnnnnnnnnnnn");
//      issoundPlaying = true;
//      playMP3("/win.mp3");
//      completedFlag = true;
//    } else if (GAME.state == "completed" && PLAYER.gameStatus == "YOU LOSE" && !completedFlag) {
//      issoundPlaying = true;
//      playMP3("/lost.mp3");
//      completedFlag = true;
//    }
    issoundPlaying = false;
    // Check stack watermark
    uxHighWaterMark0 = uxTaskGetStackHighWaterMark(NULL);
    //    Serial.print("After execution High Water Mark in soundTask task: ");
    //    Serial.println(uxHighWaterMark0);

    //    if (uxHighWaterMark0 < STACK_THRESHOLD) {
    //      // Replace this with actual server logging function
    //      sendStackWarningToServer("soundTask", uxHighWaterMark0);
    //    }
    vTaskDelay(pdMS_TO_TICKS(100));  // Adjust delay as needed
  }
}

// Socket.IO task that runs in its own thread
void socketIOTask(void *parameter) {
  UBaseType_t uxHighWaterMark1;
  uxHighWaterMark1 = uxTaskGetStackHighWaterMark(NULL);
  Serial.print("Before execution High Water Mark in socketIOTask task: ");
  Serial.println(uxHighWaterMark1);
  while (true) {
    //    checkHeap("Before implementing socketIO.loop: ");
    // Run Socket.IO loop
    if (checkWiFiConnection()) {
      socketIO.loop();
    }
    // Force garbage collection after loop
    size_t heapBefore = ESP.getFreeHeap();
    // Request FreeRTOS to release memory if possible
    //    heap_caps_check_integrity_all(true);
    if (ESP.getFreeHeap() < heapBefore) {
      //      Serial.println("Memory leak detected, attempting cleanup...");
      //      heap_caps_check_integrity_all(true);
    }
    //    checkHeap("After implementing socketIO.loop: ");
    // Small delay to prevent CPU hogging
    // Check stack watermark
    uxHighWaterMark1 = uxTaskGetStackHighWaterMark(NULL);
    //    Serial.print("After execution High Water Mark in neoTask task: ");
    //    Serial.println(uxHighWaterMark1);

    //    if (uxHighWaterMark1 < STACK_THRESHOLD) {
    // Replace this with actual server logging function
    //      sendStackWarningToServer("socketIOTask", uxHighWaterMark1);
    //    }
    vTaskDelay(20 / portTICK_PERIOD_MS);
  }
}

void activateRecoil() {
  // Directly set motor to full speed for an initial burst
  analogWrite(Vib0, MAX_PWM);
  delay(FULL_SPEED_DURATION); // Maintain full speed for the specified duration

  // Gradually ramp down motor speed
  for (int pwmValue = MAX_PWM; pwmValue >= 0; pwmValue -= 25) {
    analogWrite(Vib0, pwmValue);
    delay(RAMP_TIME); // Adjust delay to control ramp-down speed
  }

  analogWrite(Vib0, 0); // Ensure the motor is fully off
}

void playVibrationEffect() {
  // PWM values pre-calculated from pistol.mp3 (10ms per step)
  int vibrationPattern[] = {
    132,147,128,64,144,135,105,124,140,125,132,129,132,127,128,127,128,124,126,127,
    126,125,128,127,127,125,126,127,128,126,127,127,127,127,128,127,127,127,127,127,
    128,127,127,127,128,127,127,127,127,128,127,127,127,127,127,127,127,127,128,127,
    127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,
    127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,127
    // You can extend this with full waveform if needed
  };

  int patternLength = sizeof(vibrationPattern) / sizeof(vibrationPattern[0]);

  for (int i = 0; i < patternLength; i++) {
    analogWrite(Vib0, vibrationPattern[i]);
    delay(10); // 10 ms per step
  }

  // Turn off the motor after pattern finishes
  analogWrite(Vib0, 0);
}

void lightTask(void *pvParameters) {
  UBaseType_t uxHighWaterMark2;
  uxHighWaterMark2 = uxTaskGetStackHighWaterMark(NULL);
  Serial.print("Before execution High Water Mark in lightTask task: ");
  Serial.println(uxHighWaterMark2);
  while (1) {
//    if (digitalRead(Trig) == LOW && GAME.state == "running" && fireFlag == true && !counterFlag && AutoReload == 0 && TAGGER.state && touchFlag)  // Wait for trigger semaphore
      //    if (digitalRead(Trig) == LOW && fireFlag == true && TAGGER.state && AutoReload == 0 && touchFlag) // Wait for trigger semaphore
    if (xSemaphoreTake(triggerSemaphore, portMAX_DELAY) == pdTRUE)
    {
      Serial.print("Inside_lightTask: ");
      Serial.println(averagePercentage);
      activateRecoil();
    }
    esp_task_wdt_reset();
    // Check stack watermark
    uxHighWaterMark2 = uxTaskGetStackHighWaterMark(NULL);
    //    Serial.print("After execution High Water Mark in lightTask task: ");
    //    Serial.println(uxHighWaterMark2);

    //    if (uxHighWaterMark2 < STACK_THRESHOLD) {
    //      // Replace this with actual server logging function
    //      sendStackWarningToServer("lightTask", uxHighWaterMark2);
    //    }
    vTaskDelay(pdMS_TO_TICKS(20));  // Adjust delay as needed
  }
}

void neoTask(void *pvParameters) {
  UBaseType_t uxHighWaterMark3;
  uxHighWaterMark3 = uxTaskGetStackHighWaterMark(NULL);
  Serial.print("Before execution High Water Mark in neoTask task: ");
  Serial.println(uxHighWaterMark3);
  while (1) {
    if (xSemaphoreTake(triggerSemaphore1, portMAX_DELAY) == pdTRUE && stealthFlag)  // Wait for trigger semaphore  && stealthFlag
      //    if (xSemaphoreTake(triggerSemaphore1, portMAX_DELAY) == pdTRUE ) // Wait for trigger semaphore  && stealthFlag
    {
      fire_leds(1, r, g, b);
      Serial.println("fire leds excuted perfectly");
    }
    esp_task_wdt_reset();
    uxHighWaterMark3 = uxTaskGetStackHighWaterMark(NULL);
    //    Serial.print("after execution High Water Mark in neoTask task: ");
    //    Serial.println(uxHighWaterMark3);
    //    if (uxHighWaterMark3 < STACK_THRESHOLD) {
    //      // Replace this with actual server logging function
    //      sendStackWarningToServer("neoTask", uxHighWaterMark3);
    //    }
    vTaskDelay(pdMS_TO_TICKS(100));  // Adjust delay as needed
  }
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName) {
  Serial.printf("Stack overflow in task: %s\n", pcTaskName);
  abort();  // Halt the system }
}

#endif // RTOSTASK_H
