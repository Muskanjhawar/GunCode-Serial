#ifndef DISPLAY_H
#define DISPLAY_H

#include <Adafruit_GFX.h>
#include <Adafruit_ST77xx.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
#include "tagger.h"
//#include "neopixel.h"
#include "wifi_credentials.h"
int bulletCount = TAGGER.ammos;
int healthCount = PLAYER.maxHealth;
#define TFT_CS     10
#define TFT_RST    5
#define TFT_DC     6
#define TFT_MOSI   11
#define TFT_SCK    12

//#define BATTERY_WIDTH 6
//#define BATTERY_HEIGHT 8
//#define BATTERY_X 90
//#define BATTERY_Y 8
//#define averagePercentage 100

#define PLAYER_NAME "Amit"
#define PLAYER_NAME_X 5
#define PLAYER_NAME_Y 22
#define PLAYER_NAME_WIDTH 128 // Adjust according to the width of the player name

#define HEALTH_BAR_X 5
#define HEALTH_BAR_Y 78
#define HEALTH_BAR_WIDTH 15
#define HEALTH_BAR_HEIGHT 75

#define BULLETS_BAR_X 110  //108
#define BULLETS_BAR_Y 78
#define BULLETS_BAR_WIDTH 15
#define BULLETS_BAR_HEIGHT 75

#define SCORE_BOARD_HEIGHT 40
#define SCORE_BOARD_Y 135

#define HEALTH_X 5
#define HEALTH_Y 85

#define BULLETS_X 108
#define BULLETS_Y 85
#define DISPLAY_WIDTH 135  // Define the width of your display
#define DISPLAY_HEIGHT 165 // Define the height of your display

bool reviveFlag = false;

//int healthCount = 100;
//int bulletCount = 100;

SPIClass hspi(HSPI);
Adafruit_ST7735 tft = Adafruit_ST7735(&hspi, TFT_CS, TFT_DC, TFT_RST);
//Adafruit_ST7735 tft = Adafruit_ST7735(DISPLAY_WIDTH, DISPLAY_HEIGHT, &hspi, TFT_CS, TFT_DC, TFT_RST);

const unsigned char heartBitmap [] PROGMEM = {
  0b00011100, 0b01110000,
  0b00011100, 0b01110000,
  0b00111110, 0b11111000,
  0b00111110, 0b11111000,
  0b01111110, 0b11111100,
  0b01111111, 0b11111100,
  0b01111111, 0b11111100,
  0b01111111, 0b11111100,
  0b00111111, 0b11111000,
  0b00111111, 0b11111000,
  0b00011111, 0b11110000,
  0b00001111, 0b11100000,
  0b00000111, 0b11000000,
  0b00000011, 0b10000000,
  0b00000001, 0b00000000,
};
const unsigned char bulletBitmap [] PROGMEM = {
  0b00000001, 0b00000000,
  0b00000011, 0b10000000,
  0b00000111, 0b11000000,
  0b00000000, 0b00000000,
  0b00000000, 0b00000000,
  0b00000111, 0b11000000,
  0b00000111, 0b11000000,
  0b00000111, 0b11000000,
  0b00000111, 0b11000000,
  0b00000111, 0b11000000,
  0b00000111, 0b11000000,
  0b00000000, 0b00000000,
  0b00000000, 0b00000000,
  0b00000111, 0b11000000,
  0b00000111, 0b11000000,
};

const unsigned char bluetoothBitmap [] PROGMEM = {
  0b00011100,
  0b11010110,
  0b01110011,
  0b00110110,
  0b00011100,
  0b00110110,
  0b01110011,
  0b11010110,
  0b00011100
};

void signalAndbattery(uint16_t color, int percentage, String Id) {
  int barSpacing = 2; // Spacing between bars

  // Draw signal bars
  for (int i = 0; i < 4; i++) {
    int barX = 8 + i * (2 + barSpacing);
    int barSize = (i + 1) * 2; // Increase bar size for each subsequent bar
    if (WiFi.status() == WL_CONNECTED && socketIO.isConnected()) {
      tft.fillRect(barX, 8 + 2 * (4 - i - 1), 2, barSize, ST77XX_GREEN);
    }
    else if (WiFi.status() == WL_CONNECTED && !socketIO.isConnected()) {
      tft.fillRect(barX, 8 + 2 * (4 - i - 1), 2, barSize, ST77XX_YELLOW);
    }
    else if (WiFi.status() != WL_CONNECTED) {
      tft.fillRect(barX, 8 + 2 * (4 - i - 1), 2, barSize, ST77XX_RED);
    }
  }

  // Display Id information
  tft.setTextColor(ST7735_WHITE);
  tft.setTextSize(1);
  tft.setCursor(26, 8);
  tft.println("Id");
  tft.setCursor(40, 8);
  tft.println(Id);
  tft.setTextSize(2);
  tft.setCursor(49, 6);
  tft.println(":");

  // Bluetooth connection status
  tft.setTextSize(1);
  tft.setCursor(58, 8);
  if (deviceConnected)
    tft.drawBitmap(58, 8, bluetoothBitmap, 8, 9, ST7735_GREEN);
  else
    tft.drawBitmap(58, 8, bluetoothBitmap, 8, 9, ST7735_RED);

  // Draw battery outline vertically
  tft.drawRect(90, 8, 6, 8, ST77XX_WHITE);

  // Calculate battery fill height based on percentage
  int fillHeight = map(percentage, 0, 100, 0, 8 - 2);

  // Fill battery based on percentage and color it based on range
  if (percentage > 25 && percentage <= 50) {
    tft.fillRect(90 + 1, 8 + 8 - fillHeight - 1, 6 - 2, fillHeight, ST77XX_RED);
  } else if (percentage > 50 && percentage <= 75) {
    tft.fillRect(90 + 1, 8 + 8 - fillHeight - 1, 6 - 2, fillHeight, ST77XX_ORANGE);
  } else if (percentage > 75 && percentage <= 100) {
    tft.fillRect(90 + 1, 8 + 8 - fillHeight - 1, 6 - 2, fillHeight, ST77XX_GREEN);
  }

  // Clear the area where the battery percentage text is displayed
  tft.fillRect(90 + 6 + 2, 8 + 8 / 2 - 4, 25, 10, ST77XX_BLACK); // Adjust width and height for clearing

  // Write new battery percentage
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(90 + 6 + 2, 8 + 8 / 2 - 4); // Adjust text position
  tft.print(percentage); // Ensure you're using the correct 'percentage' variable here
  tft.print("%");
}


void healthBar(int x, int y, int width, int height, int healthCount) {
  // Print heart icon with health coun
  tft.fillRect(0, 76, 20, 83, ST77XX_BLACK);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);
  tft.setCursor(3, 150); // Center text horizontally
  //tft.print("\u2665 "); // Heart symbol
  tft.print(healthCount);

  // Calculate section height including spacing
  int sectionHeight = (height - 9 * 2) / 10; // Height divided by 10 sections with spacing of 2 between each section

  // Calculate the number of filled sections based on count
  int filledSections = map(healthCount, 0, PLAYER.maxHealth, 0, 10);

  // Draw each section with specified color
  for (int i = 0; i < 10; i++) {
    int sectionY = y + i * (sectionHeight + 2);

    // Set color based on section
    uint16_t sectionColor;
    if (i < 4) {
      sectionColor = ST77XX_GREEN;
    } else if (i < 7) {
      sectionColor = ST77XX_YELLOW;
    } else {
      sectionColor = ST77XX_RED;
    }

    // If the current section is below the filled sections, fill it with the specified color
    if (i >= 10 - filledSections) {
      // Draw a rounded rectangle for the section
      tft.fillRoundRect(x, sectionY, width, sectionHeight, 3, sectionColor);
    }
    // Otherwise, fill it with the background color to leave it empty
    else {
      sectionColor = 0xd6d6d6;
      tft.drawRoundRect(x, sectionY, width, sectionHeight, 3, sectionColor);
    }
  }
}


void bulletBar(int x, int y, int width, int height, int bulletCount) {
  tft.fillRect(x, 76, width, 83, ST77XX_BLACK);
  tft.setTextColor(ST77XX_WHITE);
  // Set text size to 1
  tft.setTextSize(1);
  // Print bullet icon with count
  tft.setCursor(x + 2, 150); // need to be define x and y
  tft.print(bulletCount);

  // Calculate section height including spacing
  int sectionHeight = (height - 9 * 2) / 10; // Height divided by 10 sections with spacing of 2 between each section

  // Calculate the number of filled sections based on count
  int filledSections = map(bulletCount, 0, TAGGER.ammos, 0, 10);
  Serial.print("bulletCount:");
  Serial.println(bulletCount);
  Serial.print("TAGGER.ammos");
  Serial.println(TAGGER.ammos);
  // Draw each section with specified color
  for (int i = 0; i < 10; i++) {
    int sectionY = y + i * (sectionHeight + 2);

    // Set color based on section
    uint16_t sectionColor;
    if (i < 4) {
      sectionColor = ST77XX_GREEN;
    } else if (i < 7) {
      sectionColor = ST77XX_YELLOW;
    } else {
      sectionColor = ST77XX_RED;
    }

    // If the current section is below the filled sections, fill it with the specified color
    if (i >= 10 - filledSections) {
      // Draw a rounded rectangle for the section
      tft.fillRoundRect(x, sectionY, width, sectionHeight, 3, sectionColor);
    }
    // Otherwise, fill it with the background color to leave it empty
    else {
      sectionColor = 0xd6d6d6;
      tft.drawRoundRect(x, sectionY, width, sectionHeight, 3, sectionColor);
    }
  }
}

void printRankAndScore(String rank, String score, int x, int y, int width) {

  // Draw top horizontal line
  tft.drawFastHLine(25, 50, 80, ST77XX_WHITE);
  // Draw bottom horizontal line
  tft.drawFastHLine(25, 50 + 110 - 1, 80, ST77XX_WHITE);
  // Draw left vertical line
  tft.drawFastVLine(25, 50, 110, ST77XX_WHITE);
  // Draw right vertical line
  tft.drawFastVLine(25 + 80 - 1, 50, 110, ST77XX_WHITE);

  // Set text color to white
  tft.setTextColor(ST77XX_WHITE);
  tft.fillRect(27, 52, 75, 106, ST77XX_BLACK);

  // Variables to store text boundary info
  int16_t x1, y1;
  uint16_t textWidth, textHeight;

  // Print "RANK" text
  tft.setTextSize(1);
  tft.getTextBounds("RANK", 0, 0, &x1, &y1, &textWidth, &textHeight);  // Get the width of "RANK"
  // Calculate center of the screen
  int16_t centerX = (tft.width() - textWidth) / 2;
  int16_t centerY = (tft.height() - textHeight) / 2;
  //  tft.setCursor(x + (width - textWidth) / 2, y);  // Center text horizontally for "RANK"
  // Draw the text centered on the screen
  tft.setCursor(centerX, y);
  tft.print("RANK");

  // Print rank
  tft.setTextSize(4);
  tft.getTextBounds(rank, 0, 0, &x1, &y1, &textWidth, &textHeight);  // Get the width of the rank
  tft.setCursor(x + (width - textWidth) / 2, y + 20);  // Center the rank based on its width
  tft.print(rank);

  // Print "SCORE" text
  tft.setTextSize(1);
  tft.getTextBounds("SCORE", 0, 0, &x1, &y1, &textWidth, &textHeight);  // Get the width of "SCORE"
  tft.setCursor(centerX, y + 60);  // Center text horizontally for "SCORE"
  tft.print("SCORE");

  // Print score
  tft.setTextSize(3);
  tft.getTextBounds(score, 0, 0, &x1, &y1, &textWidth, &textHeight);  // Get the width of the score
  tft.setCursor(x + (width - textWidth) / 2, y + 80);  // Center the score based on its width
  tft.print(score);
}


void display_text(String textdisplay) {
  // Fill the screen with a background color
  tft.fillScreen(ST77XX_BLACK);
  signalAndbattery(ST77XX_GREEN, averagePercentage, deviceId);
  // Set text color to white
  tft.setTextColor(ST77XX_WHITE);

  // Set text size to 2 for larger text
  tft.setTextSize(2);

  // Print "Connecting..." message
  tft.setCursor((tft.width() - 120) / 2, (tft.height() - 16) / 2); // Center text horizontally and vertically
  tft.print(textdisplay);
}

void state_queue(String name, int y, int width, int red, int green, int blue) { //call at every place where parameters are getting update
  // Set background color of the column to blue
  tft.fillScreen(ST77XX_BLACK);
  if (GAME.state != "running") {
    signalAndbattery(ST77XX_GREEN, averagePercentage, deviceId);
  }
  tft.fillRect(0, 20, width, 20, tft.color565(red, green, blue));

  // Set text color to white
  tft.setTextColor(ST77XX_WHITE);

  // Print player name
  tft.setTextSize(2);
  tft.setCursor((tft.width() - name.length() * 12) / 2, y); // Center text horizontally
  //  Serial.println((tft.width() - name.length() * 10) / 2);
  tft.print(name);
  tft.drawBitmap(4, 59, heartBitmap, 16, 15, ST7735_RED);
  tft.drawBitmap(106, 59, bulletBitmap, 12, 15, ST7735_CYAN);
  tft.drawBitmap(113, 59, bulletBitmap, 12, 15, ST7735_CYAN);
  bulletBar(BULLETS_BAR_X, BULLETS_BAR_Y, BULLETS_BAR_WIDTH, BULLETS_BAR_HEIGHT, ammosLeft); // Bullets bar
  healthBar(HEALTH_BAR_X, HEALTH_BAR_Y, HEALTH_BAR_WIDTH, HEALTH_BAR_HEIGHT, currHealth);
  printRankAndScore(PLAYER.rank, String((int)currScore), HEALTH_BAR_X + HEALTH_BAR_WIDTH + 3, 55, BULLETS_BAR_X - HEALTH_BAR_X - HEALTH_BAR_WIDTH - 10);
}
//void counter(String name, int time) {
//   tft.fillScreen(ST77XX_BLACK);
//    // Display respawn
//  tft.setTextColor(ST77XX_WHITE);
//  tft.setTextSize(2);
//    tft.setCursor((tft.width() - name.length() * 12) / 2, 10); // Center text horizontally
////  Serial.println((tft.width() - name.length() * 10) / 2);
//  tft.print(name);
//  //delay(5000); // Delay for 5 seconds
//  tft.fillRect((tft.width() - 70) / 2, (tft.height() - 20) / 2, 70, 20, ST77XX_BLACK); // Clear previous text
//  // Display countdown
//  // Draw inner circle
//  tft.fillCircle(tft.width() / 2, 85, 45, ST7735_GREEN);
//  // Draw outer circle
//  tft.fillCircle(tft.width() / 2, 85, 41, ST7735_BLACK);
//  for (int i = time/1000; i > 0; i--) {
//    tft.setTextColor(ST77XX_WHITE);
//    tft.setTextSize(3);
//    tft.setCursor((tft.width()-15) / 2, (tft.height() - 15) / 2); // Center text horizontally and vertically
//    tft.print(i);
//    delay(1000); // Delay for one second
//    tft.fillRect((tft.width() - 15) / 2, (tft.height() - 15) / 2, 30, 21, ST77XX_BLACK); // Clear previous text
//
//    //tft.fillScreen(ST77XX_BLACK);
//  }
//}



void counter_r(String name, int time) {
  tft.fillScreen(ST77XX_BLACK);
  // Display respawn
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setCursor((tft.width() - name.length() * 12) / 2, 10); // Center text horizontally
  //  Serial.println((tft.width() - name.length() * 10) / 2);
  tft.print(name);
  //delay(5000); // Delay for 5 seconds
  tft.fillRect((tft.width() - 70) / 2, (tft.height() - 20) / 2, 70, 20, ST77XX_BLACK); // Clear previous text
  // Display countdown
  // Draw inner circle
  tft.fillCircle(tft.width() / 2, 85, 45, ST7735_GREEN);
  // Draw outer circle
  tft.fillCircle(tft.width() / 2, 85, 41, ST7735_BLACK);
  for (int i = time / 1000; i > 0; i--) {
    tft.fillRect((tft.width() - 15) / 2, (tft.height() - 15) / 2, 30, 21, ST77XX_BLACK); // Clear previous text
    tft.setTextColor(ST77XX_WHITE);
    tft.setTextSize(3);
    tft.setCursor((tft.width() - 15) / 2, (tft.height() - 15) / 2); // Center text horizontally and vertically
    //    serialPrint(String(i));
    tft.print(i);
    delay(time / i);
  }
  reviveFlag = false;
  tft.fillRect((tft.width() - 15) / 2, (tft.height() - 15) / 2, 30, 21, ST77XX_BLACK); // Clear previous text
}

void socket(String textdisplay) { //call at server connection
  // Set text color to white
  tft.fillScreen(ST77XX_BLACK);
  signalAndbattery(ST77XX_GREEN, averagePercentage, deviceId);
  tft.setTextColor(ST77XX_WHITE);
  // Set text size to 2 for larger text
  tft.setTextSize(2);
  // Print "Connecting..." message
  tft.setCursor((tft.width() - 120) / 2, (tft.height() - 16) / 2); // Center text horizontally and vertically
  tft.print(textdisplay);
}

void completed( String result, String name, String rank, int score, int y, int width, int red, int green, int blue)
{
  tft.fillScreen(ST77XX_BLACK);
  signalAndbattery(ST77XX_GREEN, averagePercentage, deviceId);
  tft.fillRect(0, 20, width, 20, tft.color565(red, green, blue));

  // Set text color to white
  tft.setTextColor(ST77XX_WHITE);

  // Print player name
  tft.setTextSize(2);
  tft.setCursor((tft.width() - name.length() * 12) / 2, y); // Center text horizontally
  tft.print(name);
  //Game Over print
  tft.fillRect(0, 47, width, 20, tft.color565(red, green, blue));
  tft.setCursor(10, 50); // Center text horizontally
  tft.print("Game Over");
  //Print score
  tft.fillRect(0, 77, width, 20, tft.color565(red, green, blue));
  tft.setCursor(7, 80); // Center text horizontally
  tft.print("Score:");
  tft.print(score);
  //print rank
  tft.fillRect(0, 107, width, 20, tft.color565(red, green, blue));
  tft.setCursor(7, 110); // Center text horizontally
  tft.print("Rank: ");
  tft.print(rank);
  //Game Result
  tft.setTextSize(2);
  Serial.println("result: ");
  Serial.println(result);
  if (result == "YOU WON") {
    tft.fillRect(0, 137, width, 20, tft.color565(0, 255, 0));
  } else
    tft.fillRect(0, 137, width, 20, tft.color565(255, 0, 0));
  tft.setCursor((tft.width() - result.length() * 12) / 2, 140); // Center text horizontally
  tft.print(result);
}

#endif // DISPLAY_H
