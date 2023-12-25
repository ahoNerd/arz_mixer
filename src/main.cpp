#include <Arduino.h>
#include "SPIFFS.h"
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <AsyncElegantOTA.h>
#include <Ticker.h> // ver 4.3.0 -> 4.4.0
#include "RTClib.h"

Ticker tickerTFT;
Ticker tickerBeep;
Ticker tickerBuzzer;
Ticker tickerStepper;
RTC_DS1307 rtc;

#define stepperEna       5
#define stepperDir      13
#define stepperPul      27
#define fullSteps      800
#define tftBlkPin       16
#define swPin           36
#define rotaryDT        39
#define rotaryCL        35
#define buzzerPin       14
#define dTFT            25
#define nStage           3 // stage
#define nSpeed           3
#define triggerPin      25

// int16_t (-32768 to 32767) aka short
int16_t relayPin[] = {26, 32, 33};
long totalTimer = 0;
long timerMillis = 0;
long toStage2 = 0;
long toStage3 = 0;
// const byte maxHr = 10;
// const byte maxMnt = 59;
// const byte maxScnd = 59;
const byte maxMenu = 19;
byte menu = 0;
bool shouldReboot = 0;
bool editMode = 0;// 0 standby atau 1 edit
bool counting = false;
long lastTimerMillis;
long curRTC = 0;
char rtcJam[9];
char rtcTgl[18];
const int16_t maxPreset = 15;
int16_t myPreset = 1;
const byte defaultSpeed = 1;
const byte minSpeed = 1;
const byte maxSpeed = nSpeed;
int16_t activeSpeed[nStage] = {defaultSpeed};
const int16_t speedStep[] = {
  62,
  100,
  140
};
const byte defaultDuration = 2;
const byte minDuration = 0;
const byte maxDuration = 60;
int16_t activeDuration[nStage] = {defaultDuration};
const bool defaultFeeder = false;
bool activeFeeder[nStage] = {defaultFeeder};
const byte defaultFeederTime = 2;
const byte minFeederTime = 0;
const byte maxFeederTime = 30;
int16_t activeFeederTime[nStage] = {defaultFeederTime};
const byte defaultFeederOpening = 0;
const byte minFeederOpening = 0;
const byte maxFeederOpening = 90;
int16_t activeFeederOpening[nStage] = {defaultFeederTime};
int8_t currentStage = 0;
int8_t currentSpeed = 0;

const char *file_preset = "/file_preset.txt";

bool stepperOpen = false;
int stepperDelayMs = 500;
void runStepper() {
  if (activeFeederTime[currentStage - 1] == 0 || activeFeederOpening[currentStage - 1] == 0) {
    stepperOpen = false;
    return;
  }
  int steps = fullSteps / 360 * activeFeederOpening[currentStage - 1];
  for (int i = 0; i < steps; i++)
  {
    digitalWrite(stepperDir, stepperOpen ? HIGH : LOW);
    digitalWrite(stepperEna, LOW);
    digitalWrite(stepperPul, HIGH);
    delayMicroseconds(stepperDelayMs);
    digitalWrite(stepperPul, LOW);
    delayMicroseconds(stepperDelayMs);
  }
  if (stepperOpen) {
    stepperOpen = false;
    tickerStepper.once_ms(activeFeederTime[currentStage - 1] * 1000, runStepper);
  }
}

void relayToggle() {
  for (byte i = 0; i < nSpeed; i++) {
    pinMode(relayPin[i], OUTPUT);
    digitalWrite(relayPin[i], LOW);
  }
  if (counting && currentSpeed > 0) {
    digitalWrite(relayPin[currentSpeed - 1], HIGH);
  }
}

#include "ahoWifi.h"
#include "ahoTft.h"

void sumTimer() {
  long tmp = 0;
  int i;
  for (i = 0; i < nStage ; i++) {
    tmp += activeDuration[i];
  }
  totalTimer = timerMillis = tmp * 60000;
  toStage2 = totalTimer - activeDuration[0] * 60000;
  toStage3 = toStage2 - activeDuration[1] * 60000;
  currentStage = 0;
#ifdef devMode
  Serial.print("totalTimer: ");
  Serial.println(totalTimer);
  Serial.print("toStage2: ");
  Serial.println(toStage2);
  Serial.print("toStage3: ");
  Serial.println(toStage3);
#endif
}

#define buzzerDur 10000
bool reqBuzzer = false; // request release
void stopBuzzer() {
  if (reqBuzzer) {
    reqBuzzer = false;
    digitalWrite(buzzerPin, 0);
    sumTimer();
  }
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
              if (myPreset >= maxPreset) {
                myPreset = 1;
              } else {
                myPreset++;
              }
              break;
            case 3:
              if (activeSpeed[0] >= maxSpeed) {
                activeSpeed[0] = minSpeed;
              } else {
                activeSpeed[0]++;
              }
              break;
            case 8:
              if (activeSpeed[1] >= maxSpeed) {
                activeSpeed[1] = minSpeed;
              } else {
                activeSpeed[1]++;
              }
              break;
            case 13:
              if (activeSpeed[2] >= maxSpeed) {
                activeSpeed[2] = minSpeed;
              } else {
                activeSpeed[2]++;
              }
              break;
            case 4:
              if (activeDuration[0] >= maxDuration) {
                activeDuration[0] = minDuration;
              } else {
                activeDuration[0]++;
              }
              break;
            case 9:
              if (activeDuration[1] >= maxDuration) {
                activeDuration[1] = minDuration;
              } else {
                activeDuration[1]++;
              }
              break;
            case 14:
              if (activeDuration[2] >= maxDuration) {
                activeDuration[2] = minDuration;
              } else {
                activeDuration[2]++;
              }
              break;
            case 5:
              activeFeeder[0] = !activeFeeder[0];
              break;
            case 10:
              activeFeeder[1] = !activeFeeder[1];
              break;
            case 15:
              activeFeeder[2] = !activeFeeder[2];
              break;
            case 6:
              if (activeFeederTime[0] >= maxFeederTime) {
                activeFeederTime[0] = minFeederTime;
              } else {
                activeFeederTime[0]++;
              }
              break;
            case 11:
              if (activeFeederTime[1] >= maxFeederTime) {
                activeFeederTime[1] = minFeederTime;
              } else {
                activeFeederTime[1]++;
              }
              break;
            case 16:
              if (activeFeederTime[2] >= maxFeederTime) {
                activeFeederTime[2] = minFeederTime;
              } else {
                activeFeederTime[2]++;
              }
              break;
            case 7:
              if (activeFeederOpening[0] >= maxFeederOpening) {
                activeFeederOpening[0] = minFeederOpening;
              } else {
                activeFeederOpening[0]++;
              }
              break;
            case 12:
              if (activeFeederOpening[1] >= maxFeederOpening) {
                activeFeederOpening[1] = minFeederOpening;
              } else {
                activeFeederOpening[1]++;
              }
              break;
            case 17:
              if (activeFeederOpening[2] >= maxFeederOpening) {
                activeFeederOpening[2] = minFeederOpening;
              } else {
                activeFeederOpening[2]++;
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
              if (myPreset <= 1) {
                myPreset = maxPreset;
              } else {
                myPreset--;
              }
              break;
            case 3:
              if (activeSpeed[0] <= minSpeed) {
                activeSpeed[0] = maxSpeed;
              } else {
                activeSpeed[0]--;
              }
              break;
            case 8:
              if (activeSpeed[1] <= minSpeed) {
                activeSpeed[1] = maxSpeed;
              } else {
                activeSpeed[1]--;
              }
              break;
            case 13:
              if (activeSpeed[2] <= minSpeed) {
                activeSpeed[2] = maxSpeed;
              } else {
                activeSpeed[2]--;
              }
              break;
            case 4:
              if (activeDuration[0] <= minDuration) {
                activeDuration[0] = maxDuration;
              } else {
                activeDuration[0]--;
              }
              break;
            case 9:
              if (activeDuration[1] <= minDuration) {
                activeDuration[1] = maxDuration;
              } else {
                activeDuration[1]--;
              }
              break;
            case 14:
              if (activeDuration[2] <= minDuration) {
                activeDuration[2] = maxDuration;
              } else {
                activeDuration[2]--;
              }
              break;
            case 5:
              activeFeeder[0] = !activeFeeder[0];
              break;
            case 10:
              activeFeeder[1] = !activeFeeder[1];
              break;
            case 15:
              activeFeeder[2] = !activeFeeder[2];
              break;
            case 6:
              if (activeFeederTime[0] <= minFeederTime) {
                activeFeederTime[0] = maxFeederTime;
              } else {
                activeFeederTime[0]--;
              }
              break;
            case 11:
              if (activeFeederTime[1] <= minFeederTime) {
                activeFeederTime[1] = maxFeederTime;
              } else {
                activeFeederTime[1]--;
              }
              break;
            case 16:
              if (activeFeederTime[2] <= minFeederTime) {
                activeFeederTime[2] = maxFeederTime;
              } else {
                activeFeederTime[2]--;
              }
              break;
            case 7:
              if (activeFeederOpening[0] <= minFeederOpening) {
                activeFeederOpening[0] = maxFeederOpening;
              } else {
                activeFeederOpening[0]--;
              }
              break;
            case 12:
              if (activeFeederOpening[1] <= minFeederOpening) {
                activeFeederOpening[1] = maxFeederOpening;
              } else {
                activeFeederOpening[1]--;
              }
              break;
            case 17:
              if (activeFeederOpening[2] <= minFeederOpening) {
                activeFeederOpening[2] = maxFeederOpening;
              } else {
                activeFeederOpening[2]--;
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
  if (counting) {
    counting = false;
    digitalWrite(triggerPin, LOW);
  } else {
    if (timerMillis >= 1000) {
      counting = true;
      digitalWrite(triggerPin, HIGH);
    }
  }
  relayToggle();
}

void getFromFile(const byte mode) {
  for (byte itr = 0; itr < nStage; itr++) {
    char fileTemplate[24];
    sprintf(fileTemplate, "/%s_%02d_%d.txt", mode == 1 ? "speed" : mode == 2 ? "duration" : mode == 3 ? "feeder" : mode == 4 ? "feederTime" : "feederOpening", myPreset, itr + 1);
#ifdef devMode
    Serial.println(fileTemplate);
#endif
    int i;
    File f = SPIFFS.open(fileTemplate, "r");
    String xr = "";
    if (!f) {
#ifdef devMode
      Serial.print("File open failed\n");
#endif
    } else {
#ifdef devMode
      Serial.print("file contains: ");
#endif
      for (i = 0; i < f.size() ; i++) {
        xr += (char)f.read();
      }
#ifdef devMode
      Serial.print(xr+"\n");
#endif
      f.close();
    }

    if (mode == 1) {
      activeSpeed[itr] = xr.toFloat();
      if (xr == "") {
        activeSpeed[itr] = defaultSpeed;
      } else if (activeSpeed[itr] < minSpeed) {
        activeSpeed[itr] = minSpeed;
      } else if (activeSpeed[itr] > maxSpeed) {
        activeSpeed[itr] = maxSpeed;
      }
    }
    else if (mode == 2) {
      activeDuration[itr] = xr.toFloat();
      if (xr == "") {
        activeDuration[itr] = defaultDuration;
      } else if (activeDuration[itr] < minDuration) {
        activeDuration[itr] = minDuration;
      } else if (activeDuration[itr] > maxDuration) {
        activeDuration[itr] = maxDuration;
      }
    }
    else if (mode == 3) {
      activeFeeder[itr] = xr.toFloat() > 0 ? true : false;
    }
    else if (mode == 4) {
      activeFeederTime[itr] = xr.toFloat();
      if (xr == "") {
        activeFeederTime[itr] = defaultFeederTime;
      } else if (activeFeederTime[itr] < minFeederTime) {
        activeFeederTime[itr] = minFeederTime;
      } else if (activeFeederTime[itr] > maxFeederTime) {
        activeFeederTime[itr] = maxFeederTime;
      }
    }
    else if (mode == 5) {
      activeFeederOpening[itr] = xr.toFloat();
      if (xr == "") {
        activeFeederOpening[itr] = defaultFeederOpening;
      } else if (activeFeederOpening[itr] < minFeederOpening) {
        activeFeederOpening[itr] = minFeederOpening;
      } else if (activeFeederOpening[itr] > maxFeederOpening) {
        activeFeederOpening[itr] = maxFeederOpening;
      }
    }
    sumTimer();
  }
}

void updateData(const char *file, int16_t val = 0) {
  File f = SPIFFS.open(file, "w");
  if (f) {
    f.print(String(val));
    f.close();
  }
  sumTimer();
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
          } else if (menu == 18) {
            sumTimer();
          } else {
            if (editMode && menu == 2) {
              updateData(file_preset, myPreset);
              int i;
              for (i = 0; i < 5 ; i++) {
                getFromFile(i + 1);
              }
            }
            else if (editMode && menu == 3) {
              char fileTemplate[24];
              sprintf(fileTemplate, "/speed_%02d_%d.txt", myPreset, 1);
              updateData(fileTemplate, activeSpeed[0]);
            }
            else if (editMode && menu == 8) {
              char fileTemplate[24];
              sprintf(fileTemplate, "/speed_%02d_%d.txt", myPreset, 2);
              updateData(fileTemplate, activeSpeed[1]);
            }
            else if (editMode && menu == 13) {
              char fileTemplate[24];
              sprintf(fileTemplate, "/speed_%02d_%d.txt", myPreset, 3);
              updateData(fileTemplate, activeSpeed[2]);
            }
            else if (editMode && menu == 4) {
              char fileTemplate[24];
              sprintf(fileTemplate, "/duration_%02d_%d.txt", myPreset, 1);
              updateData(fileTemplate, activeDuration[0]);
            }
            else if (editMode && menu == 9) {
              char fileTemplate[24];
              sprintf(fileTemplate, "/duration_%02d_%d.txt", myPreset, 2);
              updateData(fileTemplate, activeDuration[1]);
            }
            else if (editMode && menu == 14) {
              char fileTemplate[24];
              sprintf(fileTemplate, "/duration_%02d_%d.txt", myPreset, 3);
              updateData(fileTemplate, activeDuration[2]);
            }
            else if (editMode && menu == 5) {
              char fileTemplate[24];
              sprintf(fileTemplate, "/feeder_%02d_%d.txt", myPreset, 1);
              updateData(fileTemplate, activeFeeder[0] ? 1 : 0);
            }
            else if (editMode && menu == 10) {
              char fileTemplate[24];
              sprintf(fileTemplate, "/feeder_%02d_%d.txt", myPreset, 2);
              updateData(fileTemplate, activeFeeder[1] ? 1 : 0);
            }
            else if (editMode && menu == 15) {
              char fileTemplate[24];
              sprintf(fileTemplate, "/feeder_%02d_%d.txt", myPreset, 3);
              updateData(fileTemplate, activeFeeder[2] ? 1 : 0);
            }
            else if (editMode && menu == 6) {
              char fileTemplate[24];
              sprintf(fileTemplate, "/feederTime_%02d_%d.txt", myPreset, 1);
              updateData(fileTemplate, activeFeederTime[0]);
            }
            else if (editMode && menu == 11) {
              char fileTemplate[24];
              sprintf(fileTemplate, "/feederTime_%02d_%d.txt", myPreset, 2);
              updateData(fileTemplate, activeFeederTime[1]);
            }
            else if (editMode && menu == 16) {
              char fileTemplate[24];
              sprintf(fileTemplate, "/feederTime_%02d_%d.txt", myPreset, 3);
              updateData(fileTemplate, activeFeederTime[2]);
            }
            else if (editMode && menu == 7) {
              char fileTemplate[24];
              sprintf(fileTemplate, "/feederOpening_%02d_%d.txt", myPreset, 1);
              updateData(fileTemplate, activeFeederOpening[0]);
            }
            else if (editMode && menu == 12) {
              char fileTemplate[24];
              sprintf(fileTemplate, "/feederOpening_%02d_%d.txt", myPreset, 2);
              updateData(fileTemplate, activeFeederOpening[1]);
            }
            else if (editMode && menu == 17) {
              char fileTemplate[24];
              sprintf(fileTemplate, "/feederOpening_%02d_%d.txt", myPreset, 3);
              updateData(fileTemplate, activeFeederOpening[2]);
            }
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
  if (counting) {
    if (now - lastCount > 1000) {// kurangi 1 per detik
      lastCount = now;
      timerMillis -= 1000;
      if (timerMillis < 1000) {
        currentStage = 0;
        counting = false;
        relayToggle();
        startBuzzer();
        digitalWrite(triggerPin, LOW);
      }
      else {
        currentStage = timerMillis < toStage3 ? 3 : timerMillis < toStage2 ? 2 : 1;
      }
    }
  }
}

int8_t lastStage = 0;
void checkStage() {
  if (lastStage != currentStage) {
    lastStage = currentStage;
    currentSpeed = currentStage == 0 ? 0 : activeSpeed[currentStage - 1];
    if (currentStage > 0) {
      relayToggle();
      stepperOpen = true;
      runStepper();
    }
  }
}

void initRTC() {
  if (!rtc.begin()) {
#ifdef devMode
    Serial.println("Couldn't find RTC");
#endif
  }
  if (!rtc.isrunning()) {
#ifdef devMode
    Serial.println("RTC is NOT running!");
#endif
    // following line sets the RTC to the date & time this sketch was compiled
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    // This line sets the RTC with an explicit date & time, for example to set
    // January 21, 2014 at 3am you would call:
    // rtc.adjust(DateTime(2014, 1, 21, 3, 0, 0));
  }
}

void loopRTC(long mls) {
	if (mls - curRTC > 1000) {
    curRTC = mls;
    DateTime now = rtc.now(); // pindah ke 
    sprintf(rtcJam, "%02d:%02d:%02d", now.hour(), now.minute(), now.second());
    sprintf(rtcTgl, "%s %02d/%02d/%d", daysOfTheWeek[now.dayOfTheWeek()], now.day(), now.month(), now.year());
#ifdef devMode
    Serial.print(rtcJam[0]);
    Serial.print(rtcJam[1]);
    Serial.print(":");
    Serial.print(rtcJam[3]);
    Serial.print(rtcJam[4]);
    Serial.print(":");
    char detik[3];
    sprintf(detik, "%02d", now.second());
    Serial.print(detik);
    Serial.print("  ");
    Serial.print(rtcTgl);
    Serial.println();
#endif
  }
}

void setup() {
  for (byte i = 0; i < nSpeed; i++) {
    pinMode(relayPin[i], OUTPUT);
    // digitalWrite(relayPin[i], HIGH);
  }
  pinMode(triggerPin, OUTPUT);
  // digitalWrite(triggerPin, HIGH);
  pinMode(rotaryDT, INPUT);
  pinMode(rotaryCL, INPUT);
  pinMode(swPin, INPUT_PULLUP);
  pinMode(buzzerPin, OUTPUT);
  pinMode(stepperEna, OUTPUT);
  pinMode(stepperDir, OUTPUT);
  pinMode(stepperPul, OUTPUT);
  initTFT();
  digitalWrite(buzzerPin, 1);
#ifdef devMode
  Serial.begin(BAUD);
  Serial.println();
#endif
  setup_wifi();
  if (SPIFFS.begin()) {
#ifdef devMode
    Serial.print("SPIFFS Initialized\n");
#endif
  }else{
#ifdef devMode
    Serial.print("SPIFFS Failed\n");
#endif
  }
  asyncWeb();
  int i;
  File f = SPIFFS.open(file_preset, "r");
  if (!f) {
#ifdef devMode
    Serial.print("File open failed\n");
#endif
  } else {
#ifdef devMode
    Serial.print("file contains: ");
#endif
    String xr;
    for (i = 0; i < f.size() ; i++) {
      xr += (char)f.read();
    }
#ifdef devMode
    Serial.print(xr + "\n");
#endif
    myPreset = xr.toInt();
    f.close();
  }
  for (i = 0; i < 5 ; i++) {
    getFromFile(i + 1);
  }
  digitalWrite(buzzerPin, 0);
  initRTC();
  tickerTFT.attach_ms(dTFT, tftLoop);
}

void loop() {
  long now = millis();
  // myRotary();
  // rotarySw(now);
  startTimer(now);
  loopRTC(now);
  checkStage();
  ws.cleanupClients();
  if (shouldReboot == 1) {
#ifdef devMode
    Serial.println("Rebooting...");
#endif
    delay(999);
    ESP.restart();
  }
}