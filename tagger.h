#ifndef TAGGER_H
#define TAGGER_H
constexpr int Vib0 PROGMEM = 15; // Pin number for motor 15 for latest guns and for hopup guns 48
constexpr int laser PROGMEM = 18;
const byte backRxPin = 17;
const byte TxPin = 8;
constexpr int Trig  = 47;
constexpr int hTrig = 16;
#define deepsleepTimer 600000

bool counterFlag = true;
bool hitflag = false;
bool fireFlag = false;
bool reloadFlag = false;
bool completedFlag = false;
volatile bool wifisetup = false;
volatile bool issoundPlaying = false;
const char* reason_str;
String receivedvalue;
bool modeFlag = false;
bool pauseFlag = false;
bool pairingFlag;
int touchValue;
int touchThreshold = 10000;
int trigCount = 0;
unsigned long switchHighTime = 0;
unsigned long currTime = 0;
unsigned long stealthModeStartTime = 0;
const unsigned long debounceDelay = 100;  // Adjust debounce delay as needed (in milliseconds)
unsigned long lastDebounceTime = 0;       // To store the last debounce time
unsigned long completedTimer = 0;
RTC_DATA_ATTR int reset_counter = 0;

bool batteryFlag = false;
String vID;
String vIp;
String vBattery;

void battery();
bool hurt_flag = false;
int AutoReload = 0;
bool isDead = false;               // Tracks if dead_func is active
#define MAX_PWM 150           // Maximum PWM value for full motor speed
#define RAMP_TIME 50       // Time in milliseconds to ramp up motor speed
#define RAMP_DOWN_TIME 50     // Time in milliseconds to ramp down motor speed
#define FULL_SPEED_DURATION 120 // Full speed duration in milliseconds
#define STACK_THRESHOLD 100  // Set your safe threshold for high water mark

unsigned long lastBlinkTime = 0;   // Tracks time for LED blinking
unsigned long lastCountdownTime = 0; // Tracks time for countdown updates
int blinkCount = 0;                // Counts the number of LED blinks
int countdown = 5;                 // Countdown timer (seconds)
bool ledOn = false;                // LED state (on/off)
int chargeValue = 0;
void serialPrint(String level, String msg);
void taggerResponseEvent();
int averagePercentage;
unsigned long previousMillis = 0;  // Variable to store the last time the function was called
bool send_Cli = false;
bool deviceConnected = false;
String deviceId; 
void logSystemHealth();
//#include <freertos/FreeRTOS.h>
//#include <freertos/task.h>
#include <Arduino.h>

struct StackReport {
  const char* taskName;
  UBaseType_t lastReported;
};

StackReport neoTaskReport     = { "neoTask",     UINT32_MAX };
StackReport lightTaskReport   = { "lightTask",   UINT32_MAX };
StackReport soundTaskReport   = { "soundTask",   UINT32_MAX };
StackReport socketIOTaskReport = { "socketIOTask", UINT32_MAX };

// TAGGER DATA
String TAGGER_ID;
int BATTERY;
class Tagger {
  public:
    bool state;
    String gunName;
    int ammos;
    int reloadTime;
    int shots;
    int damage; // health damage
};

// GAME DATA
class Game {
  public:
    String state = "idle";  // state: calibration, idle, running, paused, terminated
    int time;      // overall game time
    int wildfire;  // wildfire time
    String mode;
    unsigned long duration;
    unsigned long timer;
    int playerR,playerG, playerB;
    int deathR,deathG,deathB;
};

// PLAYER DATA
class Player {
  public:
    String name;
    String teamId;
    int maxHealth;
    int respawnTime;
    int stealthMode;
    String rank = "00";
    int score;
    String gameStatus;
    String mapColour;
    String characterName;
    int magazines;
};

// INITIATE OBJECTS
Tagger TAGGER;
Game GAME;
Player PLAYER;

// CURRENT PLAYER STATS
int currHealth;
int currScore;
int currDeaths;
int currKills;
int ammosLeft;
bool loopFlag = true;
int r = 0;
int g = 0;
int b = 0;

String team_ID;
#endif
