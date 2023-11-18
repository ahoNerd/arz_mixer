#define DISABLE_ALL_LIBRARY_WARNINGS
#include <TFT_eSPI.h>
#include "logo_big.h"   // lcd-image-converter-20161012.zip
#include "logo_small.h" // lcd-image-converter-20161012.zip
TFT_eSPI tft = TFT_eSPI();
TFT_eSprite spr = TFT_eSprite(&tft);

#define CS1  15 // bawah
#define CS2  17 // atas
#define DISPLAY_HEIGHT  240
#define DISPLAY_WIDTH   320
#define bgFColor TFT_PURPLE
#define tftStartsUpBg TFT_BLACK
#define tftStartsUpCol TFT_WHITE

uint32_t editState(byte val) {
  uint32_t ret = TFT_VIOLET;
  if (val == menu) {
    if (editMode) {
      ret = TFT_GREEN;
    } else {
      ret = TFT_RED;
    }
  }
  return ret;
}

constexpr byte barHeight = 4;
constexpr int param1 = DISPLAY_HEIGHT - barHeight;
constexpr byte lDly = 3000 / DISPLAY_WIDTH;
void loadingBar() {
  for (int i = 0; i <= DISPLAY_WIDTH; i++) {
    delay(lDly);
    tft.fillRect(0, param1, i, barHeight, TFT_RED);
  }
}

void initTFT() {
  pinMode(tftBlkPin, OUTPUT);
  pinMode(CS1, OUTPUT);
  pinMode(CS2, OUTPUT);
  digitalWrite(tftBlkPin, LOW);
  digitalWrite(CS1, LOW);
  digitalWrite(CS2, LOW);
  tft.init();
  tft.setRotation(3);
  tft.fillScreen(tftStartsUpBg);
  digitalWrite(CS1, HIGH);
  digitalWrite(CS2, LOW);
  #define logoBigW 240
  #define logoBigH 106
  tft.setSwapBytes(true);
  tft.pushImage((DISPLAY_WIDTH * 0.5) - (logoBigW * 0.5), (DISPLAY_HEIGHT * 0.5) - (logoBigH * 0.5) - 8, logoBigW, logoBigH, logo_big); // 8 geser
  tft.setSwapBytes(false);
  digitalWrite(CS2, HIGH);
  digitalWrite(CS1, LOW);
  tft.setTextColor(tftStartsUpCol);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Starting", DISPLAY_WIDTH * 0.5, DISPLAY_HEIGHT * 0.5, 4);
  delay(27);
  digitalWrite(tftBlkPin, HIGH);
  loadingBar();
}

int8_t lastTC;
byte lastDecimal;
byte lastHum;
byte lastMenu;
byte lastEditMode;
byte lastAutoTemp;
byte lastTmpMode;
byte lastHumMode;
int8_t lastTempLimit;
byte lastHumLimit;
byte lastRelayState;
const char *dscMenu[maxMenu] = {
  "Start / Stop",
  "Refresh Display",
  "Hour",
  "Minute",
  "Second",
  "Temperature Mode",
  "Temperature Limit",
  "Humidity Mode",
  "Humidity Limit"
};

constexpr byte margin = 10;
constexpr byte dblMargin = margin * 2;
constexpr byte logoW = 127;
constexpr byte logoH = 56;
constexpr byte logoTop = margin;
constexpr int tengah = (DISPLAY_WIDTH * 0.5);
constexpr int middle = (DISPLAY_HEIGHT * 0.5);
constexpr int tCBottom = DISPLAY_HEIGHT - margin;
constexpr int decimalRight = DISPLAY_WIDTH - margin;
constexpr int tCRight = decimalRight - 15; // 15 perkiraan lebar decimal
constexpr int decimalBottom = DISPLAY_HEIGHT - margin + 5; // 6 adjust
constexpr int degreTop = tCBottom - 75 + 4; // 75 dari tinggi font 8, 4 adjust
constexpr int tCLableBottom = tCBottom - 75 - 6; // 75 dari tinggi font 8, 6 adjust
constexpr int rectW = DISPLAY_WIDTH - (margin * 2);
constexpr byte rectH = 36;
constexpr byte startSprW = 104;
constexpr byte startSprH = 41;
constexpr byte startW = 100;
constexpr byte startH = 37;
constexpr int startCenter = startSprW * 0.5;
constexpr int startLeft = margin - 2;
constexpr byte ptrRad = 5;
constexpr byte ptrLeft = dblMargin + ptrRad;
constexpr int ptrRight = DISPLAY_WIDTH - ptrLeft;
constexpr byte var1 = margin + ptrLeft + ptrRad;
constexpr int var2 = DISPLAY_WIDTH - var1;

bool resetDisplay = 1;
void tftLoop() {
  if (resetDisplay) {
    digitalWrite(CS1, LOW);
    digitalWrite(CS2, LOW);
    tft.fillScreen(bgFColor);
    tft.setTextColor(TFT_WHITE, bgFColor);
    digitalWrite(CS1, HIGH);
    tft.setSwapBytes(true);
    tft.pushImage(tengah - (logoW * 0.5), logoTop, logoW, logoH, logo_small);
    tft.setSwapBytes(false);
    tft.setTextDatum(BL_DATUM);
    tft.drawString(FW_VER, tengah + (logoW * 0.5) + margin, logoH + logoTop, 1);
    tft.setTextDatum(MC_DATUM);
    tft.drawString("Climate Control", tengah, 40 + logoH, 4);
    tft.setTextDatum(TR_DATUM);
    tft.drawString("`C", decimalRight, degreTop, 2);
    tft.setTextDatum(BR_DATUM);
    tft.drawString("Temperature", decimalRight - 32, tCLableBottom, 2);
    tft.setTextDatum(TL_DATUM);
    tft.drawString("%", 121, degreTop, 2);
    tft.setTextDatum(BL_DATUM);
    tft.drawString("Humidity", 40, tCLableBottom, 2);
    digitalWrite(CS2, HIGH);
    digitalWrite(CS1, LOW);
    tft.fillSmoothRoundRect(margin, 40, rectW, rectH, 4, TFT_BLACK, bgFColor);
    tft.fillSmoothRoundRect(margin, 120, rectW, rectH, 4, TFT_BLACK, bgFColor);
    tft.setTextDatum(TC_DATUM);
    tft.drawString("Temperature Mode:", tengah, margin, 4);
    tft.drawString("Humidity Mode:", tengah, 90, 4);
  }
  if (resetDisplay || lastTempLimit != tempLimit) {
    lastTempLimit = tempLimit;
    digitalWrite(CS2, HIGH);
    digitalWrite(CS1, LOW);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextDatum(TR_DATUM);
    tft.drawNumber(tempLimit, var2, 47, 4);
  }
  if (resetDisplay || lastHumLimit != humLimit) {
    lastHumLimit = humLimit;
    digitalWrite(CS2, HIGH);
    digitalWrite(CS1, LOW);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextDatum(TR_DATUM);
    tft.drawNumber(humLimit, var2, 127, 4);
  }
  if (resetDisplay || lastTmpMode != tmpMode || lastRelayState != relayState) {
    lastTmpMode = tmpMode;
    digitalWrite(CS2, HIGH);
    digitalWrite(CS1, LOW);
    if (resetDisplay || lastRelayState != relayState) {
      lastRelayState = relayState;
      spr.createSprite(30, 30);
      spr.fillSprite(TFT_BLACK);
      spr.setTextDatum(TC_DATUM);
      spr.setTextColor(TFT_WHITE);
      spr.fillSmoothRoundRect(2, 2, 27, 27, 5, relayState ? TFT_RED : TFT_BLACK, TFT_BLACK);
      spr.drawString(relayState ? "H" : "", 15, 5, 4);
      spr.pushSprite(tengah, 43);
      spr.deleteSprite();
    }
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextDatum(TL_DATUM);
    tft.drawString(tmpMode ? "Heating" : "Cooling", var1, 47, 4);
  }
  if (resetDisplay || lastHumMode != humMode) {
    lastHumMode = humMode;
    digitalWrite(CS2, HIGH);
    digitalWrite(CS1, LOW);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextDatum(TL_DATUM);
    tft.drawString(humMode ? "Increase" : "Decrease", var1, 127, 4);
  }
  if (resetDisplay || lastHum != rH) {
    lastHum = rH;
    digitalWrite(CS1, HIGH);
    digitalWrite(CS2, LOW);
    tft.setTextColor(TFT_WHITE, bgFColor);
    tft.setTextDatum(BL_DATUM);
    tft.drawString(rH < 10 ? "0" + String(rH) : rH, margin, tCBottom, 8);
  }
  if (resetDisplay || lastTC != tC || lastDecimal != decimal) {
    lastDecimal = decimal;
    digitalWrite(CS1, HIGH);
    digitalWrite(CS2, LOW);
    tft.setTextColor(TFT_WHITE, bgFColor);
    tft.setTextDatum(BR_DATUM);
    if (resetDisplay || lastTC != tC) {
      lastTC = tC;
      tft.drawNumber(tC, tCRight, tCBottom, 8);
    }
    tft.drawString("." + String(decimal), decimalRight, decimalBottom, 4);
  }
  if (resetDisplay || lastTimerMillis != timerMillis) {
    lastTimerMillis = timerMillis;
    digitalWrite(CS2, HIGH);
    digitalWrite(CS1, LOW);
    char rntm[14];
    long detik=(timerMillis/1000)%60, menit=((timerMillis/(1000*60))%60), jam=(timerMillis/(1000*60*60))%24;
    sprintf(rntm,"%02ld:%02ld:%02ld",jam,menit,detik);
    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(TFT_WHITE, bgFColor);
    tft.drawString(rntm, decimalRight, 182, 4);
  }
  if (resetDisplay || lastAutoTemp != autoTemp || lastMenu != menu) {
    lastAutoTemp = autoTemp;
    digitalWrite(CS2, HIGH);
    digitalWrite(CS1, LOW);
    spr.createSprite(startSprW, startSprH);
    spr.fillSprite(bgFColor);
    spr.setTextDatum(TC_DATUM);
    spr.setTextColor(TFT_WHITE);
    spr.fillSmoothRoundRect(2, 2, startW, startH, 5, editState(0), bgFColor);
    spr.drawString(autoTemp ? "STOP" : "START", startCenter, 11, 4);
    spr.pushSprite(startLeft, 171);
    spr.deleteSprite();
  }
  if (resetDisplay || lastMenu != menu || lastEditMode != editMode) {
    lastMenu = menu;
    lastEditMode = editMode;
    digitalWrite(CS2, HIGH);
    digitalWrite(CS1, LOW);
    tft.fillSmoothCircle(ptrLeft, 58, ptrRad, editState(5), TFT_BLACK);
    tft.fillSmoothCircle(ptrLeft, 138, ptrRad, editState(7), TFT_BLACK);
    tft.fillSmoothCircle(ptrRight, 58, ptrRad, editState(6), TFT_BLACK);
    tft.fillSmoothCircle(ptrRight, 138, ptrRad, editState(8), TFT_BLACK);
    tft.fillRect(220, 208, 12, 3, editState(2));
    tft.fillRect(255, 208, 12, 3, editState(3));
    tft.fillRect(290, 208, 12, 3, editState(4));
    tft.setTextDatum(BC_DATUM);
    tft.setTextPadding(DISPLAY_WIDTH);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(dscMenu[menu], tengah, DISPLAY_HEIGHT, 2);
    tft.setTextPadding(0);
  }
  resetDisplay = 0;
}
