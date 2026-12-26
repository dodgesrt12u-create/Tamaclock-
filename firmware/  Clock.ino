#include <WiFi.h>
#include <time.h>
#include <sys/time.h>
#include <Wire.h>
#include <SPI.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <RTClib.h>


// add your wifi password and ssid here the clock can work without wifi because it has timing module rtc

const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";

const char* NTP_SERVER = "pool.ntp.org";
const char* TIME_ZONE = "IST-5:30";

// pins for display 

#define TFT_SCK   4
#define TFT_MOSI  6
#define TFT_CS    7
#define TFT_DC    2
#define TFT_RST   3
#define TFT_BLK   10

// pins for rotary encoder 

#define ENC_CLK 0
#define ENC_DT  1
#define ENC_SW  5

// buzzer pin

#define BUZZER_PIN 8

// data sda and scl i2c

#define I2C_SDA 20
#define I2C_SCL 21

#define MPU_ADDR 0x69


Adafruit_ST7735 tft(TFT_CS, TFT_DC, TFT_RST);

RTC_DS3231 rtc;
Preferences prefs;

//the main part of clock

DateTime currentTime;

int wakeHour = 6;
int wakeMin = 30;

int sleepHour = 22;
int sleepMin = 0;

int alarmHour = 7;
int alarmMin = 0;

bool alarmEnabled = true;
bool alarmRinging = false;

bool rtcAvailable = false;
bool mpuAvailable = false;

int menuIndex = 0;

const int TOTAL_MENUS = 10;

// the animation 

bool happy = false;
bool blink = false;

unsigned long happyUntil = 0;
unsigned long lastBlink = 0;
unsigned long lastAnim = 0;

unsigned long lastMotion = 0;

bool faceFrame = false;

// timer

unsigned long lastClockRead = 0;
unsigned long lastButton = 0;
unsigned long lastEncoder = 0;
unsigned long lastAlarm = 0;
unsigned long lastNtp = 0;
unsigned long displayUntil = 0;

unsigned long lastBacklightCheck = 0;

int lastClk = HIGH;
int lastButtonState = HIGH;

bool screenOn = true;
bool wifiSynced = false;

uint32_t lastAlarmMinute = 0;

// motion for gyro

int16_t lastGx = 0;
int16_t lastGy = 0;
int16_t lastGz = 0;

// sound 

enum SoundMode {
  SOUND_NONE,
  SOUND_CHIME,
  SOUND_ALARM
};

SoundMode soundMode = SOUND_NONE;

int chimeStep = 0;
unsigned long soundTimer = 0;

// =====================================================
// tine functions
// =====================================================

void setupTimezone() {
  setenv("TZ", TIME_ZONE, 1);
  tzset();
}

void updateSystemClock(uint32_t epoch) {
  struct timeval tv;

  tv.tv_sec = epoch;
  tv.tv_usec = 0;

  settimeofday(&tv, nullptr);
}

void updateRTCFromSystem() {
  time_t now = time(nullptr);

  if (now > 1700000000) {
    rtc.adjust(DateTime((uint32_t)now));
  }
}

void readClock() {
  if (rtcAvailable) {
    currentTime = rtc.now();
    updateSystemClock(currentTime.unixtime());
  }
}

bool isAwake() {
  int nowM = currentTime.hour() * 60 + currentTime.minute();

  int wakeM = wakeHour * 60 + wakeMin;
  int sleepM = sleepHour * 60 + sleepMin;

  if (wakeM < sleepM) {
    return nowM >= wakeM && nowM < sleepM;
  }

  return nowM >= wakeM || nowM < sleepM;
}

// =====================================================
// ntp sync
// =====================================================

void syncNTP() {

  if (strlen(WIFI_SSID) == 0 ||
      strcmp(WIFI_SSID, "YOUR_WIFI_SSID") == 0) {
    return;
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - start < 10000) {
    delay(100);
  }

  if (WiFi.status() == WL_CONNECTED) {

    configTzTime(
      TIME_ZONE,
      NTP_SERVER
    );

    struct tm info;

    if (getLocalTime(&info, 5000)) {

      time_t epoch = time(nullptr);

      if (epoch > 1700000000) {

        updateSystemClock(epoch);

        if (rtcAvailable) {
          rtc.adjust(DateTime((uint32_t)epoch));
        }

        wifiSynced = true;
        lastNtp = millis();
      }
    }
  }

  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}

// =====================================================
// settings storage 
// =====================================================

void saveSettings() {

  prefs.begin("mochi", false);

  prefs.putInt("wakeH", wakeHour);
  prefs.putInt("wakeM", wakeMin);

  prefs.putInt("sleepH", sleepHour);
  prefs.putInt("sleepM", sleepMin);

  prefs.putInt("alarmH", alarmHour);
  prefs.putInt("alarmM", alarmMin);

  prefs.putBool("alarmEn", alarmEnabled);

  prefs.end();
}

void loadSettings() {

  prefs.begin("mochi", true);

  wakeHour = prefs.getInt("wakeH", 6);
  wakeMin = prefs.getInt("wakeM", 30);

  sleepHour = prefs.getInt("sleepH", 22);
  sleepMin = prefs.getInt("sleepM", 0);

  alarmHour = prefs.getInt("alarmH", 7);
  alarmMin = prefs.getInt("alarmM", 0);

  alarmEnabled = prefs.getBool("alarmEn", true);

  prefs.end();
}

// =====================================================
// MPU6050
// =====================================================

bool writeMPU(uint8_t reg, uint8_t value) {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(value);

  return Wire.endTransmission() == 0;
}

void initMPU() {

  if (!writeMPU(0x6B, 0x00)) {
    mpuAvailable = false;
    return;
  }

  // Gyroscope configuration
  writeMPU(0x1B, 0x00);

  // Accelerometer configuration
  writeMPU(0x1C, 0x00);

  mpuAvailable = true;
}

bool readGyro(int16_t &gx, int16_t &gy, int16_t &gz) {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x43);

  if (Wire.endTransmission(false) != 0) {
    return false;
  }

  if (Wire.requestFrom(MPU_ADDR, 6, true) != 6) {
    return false;
  }

  gx = (int16_t)((Wire.read() << 8) | Wire.read());
  gy = (int16_t)((Wire.read() << 8) | Wire.read());
  gz = (int16_t)((Wire.read() << 8) | Wire.read());

  return true;
}

void pollMotion() {

  if (!mpuAvailable) return;

  if (millis() - lastMotion < 100) return;

  lastMotion = millis();

  int16_t gx, gy, gz;

  if (!readGyro(gx, gy, gz)) return;

  long delta =
    labs((long)gx - lastGx) +
    labs((long)gy - lastGy) +
    labs((long)gz - lastGz);

  lastGx = gx;
  lastGy = gy;
  lastGz = gz;

  if (delta > 9000) {

    happy = true;
    happyUntil = millis() + 4000;

    displayUntil = millis() + 15000;

    if (!alarmRinging) {
      startChime();
    }
  }
}

// =====================================================
// Sound engine
// =====================================================

void stopSound() {

  noTone(BUZZER_PIN);

  soundMode = SOUND_NONE;
}

void startChime() {

  if (alarmRinging) return;

  soundMode = SOUND_CHIME;
  chimeStep = 0;
  soundTimer = 0;
}

void startAlarm() {

  alarmRinging = true;

  soundMode = SOUND_ALARM;

  lastAlarm = millis();

  displayUntil = millis() + 60000;
}

void stopAlarm() {

  alarmRinging = false;

  stopSound();
}

void updateSound() {

  unsigned long now = millis();

  if (soundMode == SOUND_CHIME) {

    const int notes[] = {
      1046, 1318, 1568, 2093
    };

    if (now - soundTimer >= 110) {

      soundTimer = now;

      if (chimeStep < 4) {

        tone(
          BUZZER_PIN,
          notes[chimeStep],
          85
        );

        chimeStep++;

      } else {
        stopSound();
      }
    }
  }

  if (soundMode == SOUND_ALARM) {

    if (now - lastAlarm >= 400) {

      lastAlarm = now;

      static bool state = false;

      state = !state;

      if (state) {
        tone(BUZZER_PIN, 2200);
      } else {
        noTone(BUZZER_PIN);
      }
    }
  }
}

// =====================================================
// display helper
// =====================================================

uint16_t color565(uint8_t r, uint8_t g, uint8_t b) {
  return tft.color565(r, g, b);
}

void roundedPanel(
  int x,
  int y,
  int w,
  int h,
  uint16_t color
) {

  tft.fillRoundRect(
    x, y, w, h, 8, color
  );
}

void drawClock() {

  char buf[12];

  snprintf(
    buf,
    sizeof(buf),
    "%02d:%02d",
    currentTime.hour(),
    currentTime.minute()
  );

  tft.setTextSize(3);
  tft.setTextColor(ST77XX_WHITE);

  tft.setCursor(39, 8);

  tft.print(buf);

  tft.setTextSize(1);
  tft.setTextColor(0x7BEF);

  tft.setCursor(64, 38);

  char sec[8];

  snprintf(
    sec,
    sizeof(sec),
    ":%02d",
    currentTime.second()
  );

  tft.print(sec);
}

// =====================================================
// character 
// =====================================================

void drawFace(
  int cx,
  int cy,
  bool sleeping,
  bool isHappy
) {

  int bob = faceFrame ? -2 : 0;

  uint16_t faceColor =
    isHappy ? color565(255, 245, 240) :
    sleeping ? color565(165, 205, 225) :
    color565(255, 239, 190);

  // Main character
  tft.fillRoundRect(
    cx - 36,
    cy - 25 + bob,
    72,
    52,
    20,
    faceColor
  );

  tft.drawRoundRect(
    cx - 36,
    cy - 25 + bob,
    72,
    52,
    20,
    color565(255, 255, 255)
  );

  // Cheeks
  tft.fillCircle(
    cx - 23,
    cy + 8 + bob,
    5,
    color565(255, 105, 135)
  );

  tft.fillCircle(
    cx + 23,
    cy + 8 + bob,
    5,
    color565(255, 105, 135)
  );

  if (sleeping) {

    // Closed eyes
    tft.drawLine(
      cx - 19, cy - 4 + bob,
      cx - 8, cy - 4 + bob,
      ST77XX_BLACK
    );

    tft.drawLine(
      cx + 8, cy - 4 + bob,
      cx + 19, cy - 4 + bob,
      ST77XX_BLACK
    );

    tft.setTextColor(ST77XX_WHITE);
    tft.setTextSize(1);

    tft.setCursor(cx + 31, cy - 29);
    tft.print("Zz");

  } else if (isHappy) {

    // Happy curved-style eyes
    tft.drawLine(
      cx - 20, cy - 5 + bob,
      cx - 14, cy - 11 + bob,
      ST77XX_BLACK
    );

    tft.drawLine(
      cx - 14, cy - 11 + bob,
      cx - 8, cy - 5 + bob,
      ST77XX_BLACK
    );

    tft.drawLine(
      cx + 8, cy - 5 + bob,
      cx + 14, cy - 11 + bob,
      ST77XX_BLACK
    );

    tft.drawLine(
      cx + 14, cy - 11 + bob,
      cx + 20, cy - 5 + bob,
      ST77XX_BLACK
    );

    tft.fillRoundRect(
      cx - 7,
      cy + 3 + bob,
      14,
      9,
      4,
      color565(230, 75, 100)
    );

  } else {

    if (blink) {

      tft.drawLine(
        cx - 20, cy - 4 + bob,
        cx - 9, cy - 4 + bob,
        ST77XX_BLACK
      );

      tft.drawLine(
        cx + 9, cy - 4 + bob,
        cx + 20, cy - 4 + bob,
        ST77XX_BLACK
      );

    } else {

      tft.fillCircle(
        cx - 14,
        cy - 5 + bob,
        3,
        ST77XX_BLACK
      );

      tft.fillCircle(
        cx + 14,
        cy - 5 + bob,
        3,
        ST77XX_BLACK
      );
    }

    tft.drawLine(
      cx - 5, cy + 9 + bob,
      cx, cy + 12 + bob,
      ST77XX_BLACK
    );

    tft.drawLine(
      cx, cy + 12 + bob,
      cx + 5, cy + 9 + bob,
      ST77XX_BLACK
    );
  }
}

// =====================================================
// HOME SCREEN
// =====================================================

void drawHome() {

  bool sleeping = !isAwake();

  tft.fillScreen(
    color565(18, 22, 42)
  );

  // Top header
  tft.fillRoundRect(
    5, 3, 150, 17,
    6,
    color565(35, 43, 75)
  );

  tft.setTextSize(1);
  tft.setTextColor(
    color565(150, 205, 255)
  );

  tft.setCursor(12, 8);

  if (alarmRinging) {
    tft.setTextColor(ST77XX_RED);
    tft.print("WAKE UP!");
  }
  else if (happy) {
    tft.print("MOCHI IS HAPPY");
  }
  else if (sleeping) {
    tft.print("SLEEP MODE");
  }
  else {
    tft.print("MOCHI COMPANION");
  }

  // Clock
  drawClock();

  // Character
  drawFace(
    80,
    79,
    sleeping,
    happy
  );

  // Bottom information
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE);

  tft.setCursor(8, 111);

  tft.printf(
    "Wake %02d:%02d",
    wakeHour,
    wakeMin
  );

  tft.setCursor(91, 111);

  tft.printf(
    "Bed %02d:%02d",
    sleepHour,
    sleepMin
  );

  tft.setCursor(8, 122);

  tft.printf(
    "Alarm %02d:%02d %s",
    alarmHour,
    alarmMin,
    alarmEnabled ? "ON" : "OFF"
  );
}

// =====================================================
// SETTINGS SCREEN
// =====================================================

void drawSettings() {

  tft.fillScreen(
    color565(18, 22, 42)
  );

  tft.fillRect(
    0, 0, 160, 21,
    color565(40, 70, 115)
  );

  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);

  tft.setCursor(8, 7);
  tft.print("MOCHI SETTINGS");

  int y = 31;

  const char* labels[] = {
    "Current time",
    "Wake hour",
    "Wake minute",
    "Sleep hour",
    "Sleep minute",
    "Alarm hour",
    "Alarm minute",
    "Alarm enable"
  };

  char values[8][12];

  snprintf(values[0], 12, "%02d:%02d",
    currentTime.hour(), currentTime.minute());

  snprintf(values[1], 12, "%02d", wakeHour);
  snprintf(values[2], 12, "%02d", wakeMin);
  snprintf(values[3], 12, "%02d", sleepHour);
  snprintf(values[4], 12, "%02d", sleepMin);
  snprintf(values[5], 12, "%02d", alarmHour);
  snprintf(values[6], 12, "%02d", alarmMin);
  snprintf(values[7], 12, "%s",
    alarmEnabled ? "ON" : "OFF");

  for (int i = 0; i < 8; i++) {

    bool selected = (menuIndex == i + 1);

    if (selected) {
      tft.fillRoundRect(
        4, y - 3, 152, 13,
        4,
        color565(55, 90, 145)
      );
    }

    tft.setTextColor(
      selected ? ST77XX_YELLOW : ST77XX_WHITE
    );

    tft.setCursor(9, y);

    tft.print(labels[i]);

    tft.setCursor(113, y);

    tft.print(values[i]);

    y += 12;
  }

  tft.setTextColor(
    color565(140, 160, 185)
  );

  tft.setCursor(8, 124);
  tft.print("Rotate: Change  Press: Next");
}

// =====================================================
// DISPLAY UPDATE
// =====================================================

void drawUI() {

  if (!screenOn) return;

  if (menuIndex == 0) {
    drawHome();
  } else {
    drawSettings();
  }
}

// =====================================================
// ENCODER
// =====================================================

int wrapValue(
  int value,
  int delta,
  int minimum,
  int maximum
) {

  value += delta;

  if (value > maximum) return minimum;
  if (value < minimum) return maximum;

  return value;
}

void changeCurrentTime(int hour, int minute) {

  struct tm info = {0};

  info.tm_year = currentTime.year() - 1900;
  info.tm_mon = currentTime.month() - 1;
  info.tm_mday = currentTime.day();

  info.tm_hour = hour;
  info.tm_min = minute;
  info.tm_sec = 0;

  time_t epoch = mktime(&info);

  if (epoch > 0 && rtcAvailable) {
    rtc.adjust(DateTime((uint32_t)epoch));
    updateSystemClock((uint32_t)epoch);
  }

  readClock();
}

void handleEncoder() {

  int clk = digitalRead(ENC_CLK);

  if (clk != lastClk && clk == LOW) {

    int delta =
      digitalRead(ENC_DT) != clk ? 1 : -1;

    lastEncoder = millis();

    displayUntil = millis() + 15000;

    screenOn = true;
    digitalWrite(TFT_BLK, HIGH);

    if (alarmRinging) {

      stopAlarm();

    } else if (menuIndex == 0) {

      
      menuIndex = 1;

    } else {

      switch (menuIndex) {

        case 1:
          changeCurrentTime(
            wrapValue(currentTime.hour(), delta, 0, 23),
            currentTime.minute()
          );
          break;

        case 2:
          wakeHour = wrapValue(wakeHour, delta, 0, 23);
          saveSettings();
          break;

        case 3:
          wakeMin = wrapValue(wakeMin, delta, 0, 59);
          saveSettings();
          break;

        case 4:
          sleepHour = wrapValue(sleepHour, delta, 0, 23);
          saveSettings();
          break;

        case 5:
          sleepMin = wrapValue(sleepMin, delta, 0, 59);
          saveSettings();
          break;

        case 6:
          alarmHour = wrapValue(alarmHour, delta, 0, 23);
          saveSettings();
          break;

        case 7:
          alarmMin = wrapValue(alarmMin, delta, 0, 59);
          saveSettings();
          break;

        case 8:
          alarmEnabled = !alarmEnabled;
          saveSettings();
          break;
      }
    }

    drawUI();
  }

  lastClk = clk;

  int button = digitalRead(ENC_SW);

  if (button == LOW &&
      lastButtonState == HIGH &&
      millis() - lastButton > 40) {

    lastButton = millis();

    displayUntil = millis() + 15000;

    screenOn = true;
    digitalWrite(TFT_BLK, HIGH);

    if (alarmRinging) {
      stopAlarm();
    }
    else {
      menuIndex++;

      if (menuIndex >= TOTAL_MENUS) {
        menuIndex = 0;
      }
    }

    drawUI();
  }

  lastButtonState = button;
}

// =====================================================
// ALARM
// =====================================================

void checkAlarm() {

  if (!alarmEnabled || alarmRinging) return;

  if (currentTime.second() != 0) return;

  uint32_t minuteKey =
    currentTime.unixtime() / 60;

  if (minuteKey == lastAlarmMinute) return;

  lastAlarmMinute = minuteKey;

  if (currentTime.hour() == alarmHour &&
      currentTime.minute() == alarmMin) {

    startAlarm();
    drawUI();
  }
}

// =====================================================
// BACKLIGHT MANAGEMENT
// =====================================================

void manageBacklight() {

  if (millis() - lastBacklightCheck < 500) return;

  lastBacklightCheck = millis();

  bool keepOn =
    isAwake() ||
    menuIndex != 0 ||
    alarmRinging ||
    happy ||
    millis() < displayUntil;

  if (keepOn != screenOn) {

    screenOn = keepOn;

    digitalWrite(
      TFT_BLK,
      screenOn ? HIGH : LOW
    );

    if (screenOn) {
      drawUI();
    }
  }
}

// =====================================================
// SETUP
// =====================================================

void setup() {

  Serial.begin(115200);

  setupTimezone();

  pinMode(TFT_BLK, OUTPUT);
  digitalWrite(TFT_BLK, HIGH);

  pinMode(BUZZER_PIN, OUTPUT);
  noTone(BUZZER_PIN);

  pinMode(ENC_CLK, INPUT_PULLUP);
  pinMode(ENC_DT, INPUT_PULLUP);
  pinMode(ENC_SW, INPUT_PULLUP);

  lastClk = digitalRead(ENC_CLK);
  lastButtonState = digitalRead(ENC_SW);

  loadSettings();

  // I2C
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);

  // RTC
  if (rtc.begin()) {

    rtcAvailable = true;

    if (rtc.lostPower()) {

      // Temporary initial time from compilation.
      // NTP will correct it when available.
      struct tm buildTime = {0};

      strptime(
        __DATE__ " " __TIME__,
        "%b %d %Y %H:%M:%S",
        &buildTime
      );

      time_t epoch = mktime(&buildTime);

      if (epoch > 0) {
        rtc.adjust(DateTime((uint32_t)epoch));
      }
    }

    readClock();

  } else {

    Serial.println("DS3231 not detected!");
  }

  // MPU6050
  initMPU();

  if (mpuAvailable) {

    int16_t gx, gy, gz;

    if (readGyro(gx, gy, gz)) {
      lastGx = gx;
      lastGy = gy;
      lastGz = gz;
    }
  }

  // SPI
  SPI.begin(
    TFT_SCK,
    -1,
    TFT_MOSI,
    TFT_CS
  );

  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);

  tft.fillScreen(ST77XX_BLACK);

  // Initial NTP sync
  syncNTP();

  readClock();

  displayUntil = millis() + 15000;

  drawUI();

  Serial.println("MOCHI started.");
}

// =====================================================
// main loop
// =====================================================

void loop() {

  unsigned long now = millis();

  handleEncoder();

  pollMotion();

  updateSound();

  // Read RTC once per second
  if (now - lastClockRead >= 1000) {

    lastClockRead = now;

    readClock();

    checkAlarm();

    drawUI();
  }

  // Character animation
  if (now - lastAnim >= 450) {

    lastAnim = now;

    faceFrame = !faceFrame;

    if (menuIndex == 0 && screenOn) {
      drawUI();
    }
  }

  // Eye blinking
  if (now - lastBlink >= 3500) {

    lastBlink = now;

    blink = true;

    if (menuIndex == 0 && screenOn) {
      drawUI();
    }

    blink = false;
  }
  // Happy expression timeout

if (happy && now >= happyUntil) {

    happy = false;

    drawUI();

  }
    manageBacklight()
    
    if (now - lastNtp >= 21600000UL)
      

    syncNTP();

    lastNtp = millis();

    readClock();
  }
}

    
