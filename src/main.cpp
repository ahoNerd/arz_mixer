#include <Arduino.h>
#include "SPIFFS.h"
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <AsyncElegantOTA.h>
#include <Ticker.h> // ver 4.3.0 -> 4.4.0
#include "ClosedCube_HDC1080.h" // -40 to 70°C, Humidity Accuracy ±2% (typical), Temperature Accuracy ±0.2°C (typical)

ClosedCube_HDC1080 hdc1080;
Ticker tickerTFT;
Ticker tickerBeep;
Ticker tickerBuzzer;

#define MAX_HUM         90
#define MIN_HUM         10
#define relayPin        26
#define tftBlkPin       16
#define swPin           36
#define rotaryDT        39
#define rotaryCL        35
#define buzzerPin       14
#define primaryColor    "#4342ff"
#define dTFT            25
#define dTemp           1000

long timerMillis = 0;
byte timerH = 0;//3600000 = 1jam
byte timerM = 0;//60000 = 1menit
byte timerS = 0;//1000 = 1detik
const byte maxHr = 10;
const byte maxMnt = 59;
const byte maxScnd = 59;
int8_t tempLimit = 30;
byte humLimit = 60;
int8_t tPrevious = 0; // int8_t (-128 to 127)
int8_t tC = 0;
const byte maxTC = 99;
byte rH = 60;
const byte maxRH = 99;
byte decimal;
const byte maxMenu = 9;
byte menu = 0;
bool editMode = 0;// 0 standby atau 1 edit
bool counting = 0;
byte autoTemp = 0;
byte relayState = 0;
bool enTimer = 1;
long lastTimerMillis;
byte tmpMode = 1;
byte humMode = 1;

void relayToggle(int st) {
  if (relayState!=st) {
    digitalWrite(relayPin, st);
    relayState = st;
  }
}

void reqTemp() {
  tPrevious = tC;
  double tempC = hdc1080.readTemperature();
  rH = round(hdc1080.readHumidity());
  rH = rH > maxRH ? maxRH : rH; // karena hanya menampilkan 2 digit, hapus kalo mau menampilkan 100
  tC = tempC;
  tC = tC > maxTC ? maxTC : tC;
  decimal = (tempC - tC) * 10; // kalo pake round, 0.98 dibuletin jd 100
#ifdef devMode
  Serial.print("tC: ");  Serial.print(tC);  Serial.print("."); Serial.print(decimal); Serial.println();
#endif
}

byte tercapai = 0;
long lastTemp = 0;
void tempLoop(long now) {
  if (now - lastTemp > dTemp) {
    lastTemp = now;
    reqTemp();
    if (autoTemp == 1) {
      if (tC >= tempLimit) {
        relayToggle(0);
        if (!counting) {
          tercapai++;
          if (timerMillis >= 1000 && tercapai > 1) {
            tercapai = 0;
            counting = 1;
            editMode = 0;
          }
        }
      } else {
        relayToggle(1);
        tercapai = 0; // reset ke 0 supaya minimal 2x berturut2 baru mulai counting
      }
    }
  }
}

#include "ahoWifi.h"
#include "ahoTft.h"

#define buzzerDur 10000
bool reqBuzzer = false; // request release
void stopBuzzer() {
  reqBuzzer = false;
  digitalWrite(buzzerPin, 0);
}

void startBuzzer() {
  reqBuzzer = true;
  digitalWrite(buzzerPin, 1);
  tickerBuzzer.once_ms(buzzerDur, stopBuzzer);
}

void stopBeep() {
  digitalWrite(buzzerPin, 0);
}

#define beepDur 36
void startBeep() {
  digitalWrite(buzzerPin, 1);
  tickerBeep.once_ms(beepDur, stopBeep);
}

void sumTimer() {
  timerMillis = (timerH * 3600000) + (timerM * 60000) + (timerS * 1000);
}

uint8_t lrmem = 3;
int lrsum = 0;
int8_t rotary() { // https://www.pinteric.com/rotary.html?fbclid=IwAR2RjxjL8GYMxHs3CC-NjQ7h28q_e-8uD30w1AajcEHVSPI7ZAuHwlF1CTI
  static int8_t TRANS[] = {0,-1,1,14,1,0,14,-1,-1,14,0,1,14,1,-1,0};
  int8_t l, r;
  const byte cycle = 4; // 4 untuk 20 step, 2 untuk 30 step
  l = digitalRead(rotaryCL);
  r = digitalRead(rotaryDT);
  lrmem = ((lrmem & 0x03) << 2) + 2*l + r;
  lrsum = lrsum + TRANS[lrmem];
  if (lrsum % cycle != 0) return(0); // encoder not in the neutral state
  if (lrsum == cycle) { // encoder in the neutral state
    lrsum=0;
    return(1);
  }
  if (lrsum == -cycle) {
    lrsum = 0;
    return(-1);
  }
  lrsum = 0; // lrsum > 0 if the impossible transition
  return(0);
}

void myRotary() {
  int8_t res;
  res = rotary();
  if (res!=0) {
    startBeep();
    if (reqBuzzer) {
      stopBuzzer();
    } else {
      if (res == 1) {
        if (editMode) {
          switch (menu) {
            case 2:
              if (timerH >= maxHr) {
                timerH = 0;
              } else {
                timerH++;
              }
              sumTimer();
              break;
            case 3:
              if (timerM >= maxMnt) {
                timerM = 0;
              } else {
                timerM++;
              }
              sumTimer();
              break;
            case 4:
              if (timerS >= maxScnd) {
                timerS = 0;
              } else {
                timerS++;
              }
              sumTimer();
              break;
            case 6:
              if (tempLimit >= MAX_TEMP) {
                tempLimit = MIN_TEMP;
              } else {
                tempLimit++;
              }
              break;
            case 8:
              if (humLimit >= MAX_HUM) {
                humLimit = MIN_HUM;
              } else {
                humLimit++;
              }
              break;
          }
        } else {
          if (menu >= maxMenu - 1) {
            menu = 0;
          } else {
            menu++;
          }
        }
#ifdef devMode
        Serial.println("UP");
#endif
      }
      if (res == -1) {
        if (editMode) {
          switch (menu) {
            case 2:
              if (timerH <= 0) {
                timerH = maxHr;
              } else {
                timerH--;
              }
              sumTimer();
              break;
            case 3:
              if (timerM <= 0) {
                timerM = maxMnt;
              } else {
                timerM--;
              }
              sumTimer();
              break;
            case 4:
              if (timerS <= 0) {
                timerS = maxScnd;
              } else {
                timerS--;
              }
              sumTimer();
              break;
            case 6:
              if (tempLimit <= MIN_TEMP) {
                tempLimit = MAX_TEMP;
              } else {
                tempLimit--;
              }
              break;
            case 8:
              if (humLimit <= MIN_HUM) {
                humLimit = MAX_HUM;
              } else {
                humLimit--;
              }
              break;
          }
        } else {
          if (menu == 0) {
            menu = maxMenu - 1;
          } else {
            menu--;
          }
        }
#ifdef devMode
        Serial.println("DOWN");
#endif
      }
    }
  }
}

void startStop() {
  if (autoTemp) {
    autoTemp = 0;
    relayToggle(0);
  } else {
    if (((timerMillis >= 1000 || !enTimer) && tempLimit > tC) || counting) {
      autoTemp = 1;
    }
  }
}

#define bounce 27
long lastSW = 0;
bool swPinState = false;
void rotarySw(long now) {
  if (now - lastSW > bounce) {
    lastSW = now;
    bool state = digitalRead(swPin); // untuk mencegah repetisi
    if (state != swPinState) {
      if (state == LOW) {
        startBeep();
        if (reqBuzzer) {
          stopBuzzer();
        } else {
          if (menu == 1) {
            resetDisplay = 1;
          } else if (menu == 0) {
            startStop();
          } else if (!counting && menu == 5) {
            tmpMode = !tmpMode;
          } else if (!counting && menu == 7) {
            humMode = !humMode;
          } else if (counting && menu > 1 && menu < 5) {
            //ga bisa setting timer kalau sudah mulai timer
          } else {
            editMode = !editMode;
          }
        }
#ifdef devMode
        Serial.println("SW");
#endif
      }
      swPinState = state;
    }
  }
}

long lastCount = 0;
void startTimer(long now) {
  if (autoTemp && counting) {
    if (now - lastCount > 1000) {// kurangi 1 per detik
      lastCount = now;
      timerMillis -= 1000;
      if (timerMillis < 1000) {
        autoTemp = 0;
        counting = 0;
        // timerH = timerM = timerS = 0;
        relayToggle(0);
        startBuzzer();
      }
    }
  }
}

void setup() {
  pinMode(relayPin, OUTPUT);
  pinMode(rotaryDT, INPUT);
  pinMode(rotaryCL, INPUT);
  pinMode(swPin, INPUT_PULLUP);
  pinMode(buzzerPin, OUTPUT);
  initTFT();
  digitalWrite(buzzerPin, 1);
#ifdef devMode
  Serial.begin(BAUD);
  Serial.println();
#endif
  setup_wifi();
  hdc1080.begin(0x40);
#ifdef devMode
  Serial.print("Manufacturer ID=0x");
  Serial.println(hdc1080.readManufacturerId(), HEX); // 0x5449 ID of Texas Instruments
  Serial.print("Device ID=0x");
  Serial.println(hdc1080.readDeviceId(), HEX); // 0x1050 ID of the device
#endif
  delay(dTemp * 0.5);
  digitalWrite(buzzerPin, 0);
  reqTemp();
  tickerTFT.attach_ms(dTFT, tftLoop);
}

void loop() {
  long now = millis();
  tempLoop(now);
  myRotary();
  rotarySw(now);
  startTimer(now);
}