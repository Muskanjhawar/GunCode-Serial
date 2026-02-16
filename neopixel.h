#include <Adafruit_NeoPixel.h>
#include "ota.h"

#define NUM_LEDS1 20
#define NUM_LEDS2 8
#define NUM_LEDS3 7
#define Team_leds 9
#define Health 13
#define Fire 21
#define DELAYVAL 50  // Time (in milliseconds) to pause between LEDs

bool touchFlag = false;
volatile bool stealthFlag = true;
bool neoFire = false;
unsigned long previousMillis1 = 0;
int brightness = 0;  // Current brightness level
int fadeAmount = 5;

void handleReloadButton();
void updateDeadFunc();

Adafruit_NeoPixel strip1 = Adafruit_NeoPixel(NUM_LEDS1, Team_leds, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel strip2 = Adafruit_NeoPixel(NUM_LEDS2, Fire, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel strip3 = Adafruit_NeoPixel(NUM_LEDS3, Health, NEO_GRB + NEO_KHZ800);


void sendStackWarningToServer(const char* taskName, UBaseType_t highWaterMark) {
  // Format message (use HTTP/BLE/MQTT/etc. depending on your system)
  String message = String("Warning: Low Stack in ") + taskName +
                   " | Free Stack: " + String(highWaterMark) +
                   " | Time: " + String(millis());

  serialPrint("warn", message);

  // Example placeholder (replace with your actual sending logic)
  // sendToServer("/stack-warning", message);
}

void Game_ON(int red, int green, int blue, int flag) {
  strip1.fill(strip1.Color(0, 0, 0));
  strip1.show();
  if (flag == 0) {
    strip1.setPixelColor(0, strip1.Color(red, green, blue));
    strip1.show();
  } else if (flag == 1) {
    strip1.fill(strip1.Color(red, green, blue));
    strip1.show();
  } else {
  }
}
void vest_light(int red, int green, int blue, int flag) {
  if (flag == 1) {
    for (int i = 0; i < 2; i++) {
      strip1.fill(strip1.Color(0, 0, 0));
      strip1.show();
      delay(250);
      strip1.setPixelColor(0, strip1.Color(red, green, blue));
      strip1.show();
      delay(250);
    }
    strip1.clear();
    strip1.fill(strip1.Color(r, g, b));
    strip1.show();
  } else if (flag == 2) {
  }
}

void counter(String name, int time) {
  //  socketIO.loop();
  tft.fillScreen(ST77XX_BLACK);

  // Display respawn text
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setCursor((tft.width() - name.length() * 12) / 2, 10);  // Center text horizontally
  tft.print(name);

  // Display countdown
  int centerX = tft.width() / 2;
  int centerY = 85;
  int radius = 45;
  int innerRadius = 41;
  int totalSegments = time / 1000;

  // Draw initial green circle
  tft.fillCircle(centerX, centerY, radius, ST7735_GREEN);
  tft.fillCircle(centerX, centerY, innerRadius, ST7735_BLACK);

  for (int i = totalSegments; i > 0; i--) {
    // Draw countdown number
    socketIO.loop();
    tft.setTextColor(ST77XX_WHITE);
    tft.setTextSize(3);
    tft.setCursor((tft.width() - 15) / 2, (tft.height() - 15) / 2);  // Center text horizontally and vertically
    tft.print(i);
    delay(1000);  // Wait for 1 second

    // Calculate start and end angles for the segment (in radians)
    float startAngle = (totalSegments - i) * (360.0 / totalSegments) * (PI / 180.0);
    float endAngle = (totalSegments - i + 1) * (360.0 / totalSegments) * (PI / 180.0);

    // Clear the segment with added overlap for complete coverage
    for (float angle = startAngle - 0.01; angle <= endAngle + 0.01; angle += 0.002) {  // Smaller step + overlap
      for (int r = innerRadius - 1; r <= radius + 1; r++) {                            // Overlap the radius slightly
        int x = centerX + cos(angle) * r;
        int y = centerY + sin(angle) * r;
        tft.drawPixel(x, y, ST77XX_BLACK);  // Clear the pixel by setting it to black
      }
    }

    // Clear the countdown number
    tft.fillRect((tft.width() - 15) / 2, (tft.height() - 15) / 2, 30, 21, ST77XX_BLACK);  // Clear previous text
  }

  // Clear the final countdown number
  tft.fillRect((tft.width() - 15) / 2, (tft.height() - 15) / 2, 30, 21, ST77XX_BLACK);  // Clear final text
}
void controlBrightness(long interval, int red, int green, int blue) {
  unsigned long currentMillis = millis();

  // Check if it's time to update the brightness
  if (currentMillis - previousMillis1 >= interval) {
    // Save the last time you updated the brightness
    previousMillis1 = currentMillis;

    // Adjust the brightness for all pixels on strip1, strip2, and strip3
    for (int i = 0; i < strip1.numPixels(); i++) {
      uint32_t color = strip1.Color(red * brightness / 255, green * brightness / 255, blue * brightness / 255);
      strip1.setPixelColor(i, color);  // Update strip1
      strip2.setPixelColor(i, color);  // Update strip2
      strip3.setPixelColor(i, color);  // Update strip3
    }

    // Show the updates for all strips
    strip1.show();
    strip2.show();
    strip3.show();

    // Change the brightness for the next time through the loop
    brightness = brightness + fadeAmount;

    // Reverse the direction of the fading at the ends of the fade
    if (brightness <= 0 || brightness >= 255) {
      fadeAmount = -fadeAmount;
    }
  }
}

void fire_leds(int repeat, int red, int green, int blue) {
  //  for (int k = 1; k <= repeat; k++) {
  for (int i = 0; i < NUM_LEDS2; i++) {
    strip2.setPixelColor(i, strip2.Color(red, green, blue));
    strip2.show();
    delay(10);
  }
  for (int j = 0; j < NUM_LEDS2; j++) {
    strip2.setPixelColor(j, strip2.Color(0, 0, 0));
    strip2.show();
    delay(10);
  }
  //  }
}


void health_leds(int red, int green, int blue) {
  strip3.fill(strip3.Color(red, green, blue));
  //  strip3.setPixelColor(6, strip3.Color(255, 0, 0) );
  strip3.show();
}
void displayHealth(int health, int red, int green, int blue) {
  //   Calculate how many LEDs should be lit based on health percentage
  int num_leds_lit = map(health, 0, 100, 0, 6);
  // Display health on the NeoPixel strip
  for (int i = 0; i < 6; i++) {
    if (i < num_leds_lit) {
      // Set color for lit LEDs (e.g., green for healthy)
      strip3.setPixelColor(i, strip3.Color(red, green, blue));  // Green
    } else {
      // Set color for unlit LEDs (e.g., red for depleted health)
      strip3.setPixelColor(i, strip3.Color(0, 0, 0));  // Red
      //      Serial.println(i);
    }
  }
  strip3.show();  // Update NeoPixel strip
}
void travelSingleLED(int red, int green, int blue) {
  static int ledPosition = 0;               // Variable to store the current LED position
  static unsigned long previousMillis = 0;  // Variable to store the previous time LED was updated
  const unsigned long interval = 25;        // Interval between LED updates in milliseconds
  // Get the current time
  unsigned long currentMillis = millis();
  // Check if it's time to update the LED position
  if (currentMillis - previousMillis >= interval) {
    // Turn off the previously lit LED
    strip1.setPixelColor(ledPosition, 0);
    // Increment the LED position to travel along the strip
    ledPosition = (ledPosition + 1) % 24;
    // Turn on the LED at the new position
    strip1.setPixelColor(ledPosition, strip1.Color(red, green, blue));
    // Update the NeoPixel strip
    strip1.show();
    // Update the previous time LED was updated
    previousMillis = currentMillis;
  }
}

void travelTripleLED(int red, int green, int blue) {
  static int ledPosition = 0;               // Variable to store the current LED position
  static unsigned long previousMillis = 0;  // Variable to store the previous time LED was updated
  const unsigned long interval = 25;        // Interval between LED updates in milliseconds
  const int numLEDs = 24;                   // Number of LEDs on the strip
  const int trailLength = 3;                // Number of LEDs to light up in the trail

  // Get the current time
  unsigned long currentMillis = millis();

  // Check if it's time to update the LED position
  if (currentMillis - previousMillis >= interval) {
    // Turn off the previously lit LEDs
    for (int i = 0; i < trailLength; i++) {
      int offLED = (ledPosition + i) % numLEDs;
      strip1.setPixelColor(offLED, 0);
    }

    // Increment the LED position to travel along the strip
    ledPosition = (ledPosition + 1) % numLEDs;

    // Turn on the LEDs at the new position
    for (int i = 0; i < trailLength; i++) {
      int onLED = (ledPosition + i) % numLEDs;
      strip1.setPixelColor(onLED, strip1.Color(red, green, blue));
    }

    // Update the NeoPixel strip
    strip1.show();

    // Update the previous time LED was updated
    previousMillis = currentMillis;
  }
}


//void neoTask1(void *pvParameters)
//{
////  UBaseType_t uxHighWaterMark2;
////  uxHighWaterMark2 = uxTaskGetStackHighWaterMark( NULL );
////        Serial.print("Before execution High Water Mark in neoTask1 task: ");
////        Serial.println(uxHighWaterMark2);
//  while (1)
//  {
////    if(neoFire){
////      fire_leds(1,r,g,b);
////      neoFire = false;
////      }
//      if(GAME.state == "running" && !counterFlag){
//        if(hitflag == false){
//          if(stealthFlag){
//              travelTripleLED(r,g,b);
//            }
//          else{
//              strip1.clear();
//              strip2.clear();
//              strip3.clear();
//              strip1.show();
//              strip2.show();
//              strip3.show();
//          }
////          serialPrint("1");
//        }
//        strip3.setPixelColor(6, strip3.Color(r, g, b));
//        strip3.show();
//        else{
//            if(reviveFlag){
//                counter_r("Reviving", 5000);
//            }
//          }
//      }
//      else if(GAME.state == "paused"){
//           controlBrightness(41,r,g,b);
//        }
//        esp_task_wdt_reset();
//      vTaskDelay(pdMS_TO_TICKS(25)); // Adjust delay as needed
//    }
//}
