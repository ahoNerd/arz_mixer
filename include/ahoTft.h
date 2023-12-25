#define DISABLE_ALL_LIBRARY_WARNINGS
#include <TFT_eSPI.h>
#include "logo_big.h"   // lcd-image-converter-20161012.zip
#include "logo_small.h" // lcd-image-converter-20161012.zip
#include "rotating.h"   // lcd-image-converter-20161012.zip
#include "rotating2.h"  // lcd-image-converter-20161012.zip
TFT_eSPI tft = TFT_eSPI();
TFT_eSprite spr = TFT_eSprite(&tft);

#define CSL  17 // kiri, active low
#define CSR  15 // kanan, active low
#define DISPLAY_HEIGHT  480
#define DISPLAY_WIDTH   320
#define bgFColor TFT_BLUE
#define tftStartsUpBg TFT_BLACK
#define tftStartsUpCol TFT_WHITE
#define rectBG TFT_BLACK
#define editCol TFT_GREEN

uint32_t editState(byte val) {
  uint32_t ret = rectBG;
  if (val == menu) {
    if (editMode) {
      ret = editCol;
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
  pinMode(CSL, OUTPUT);
  pinMode(CSR, OUTPUT);
  digitalWrite(tftBlkPin, LOW);
  digitalWrite(CSL, LOW);
  digitalWrite(CSR, LOW);
  tft.init();
  tft.setRotation(2);
  tft.fillScreen(tftStartsUpBg);
  digitalWrite(CSL, HIGH);
  digitalWrite(CSR, LOW);
  #define logoBigW 310
  #define logoBigH 112
  tft.setSwapBytes(true);
  tft.pushImage((DISPLAY_WIDTH * 0.5) - (logoBigW * 0.5), (DISPLAY_HEIGHT * 0.5) - (logoBigH * 0.5) - 8, logoBigW, logoBigH, logo_big); // 8 geser
  tft.setSwapBytes(false);
  digitalWrite(CSR, HIGH);
  digitalWrite(CSL, LOW);
  tft.setTextColor(tftStartsUpCol);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Starting", DISPLAY_WIDTH * 0.5, DISPLAY_HEIGHT * 0.5, 4);
  delay(27);
  digitalWrite(tftBlkPin, HIGH);
  loadingBar();
}

byte lastMenu;
byte lastEditMode;
bool lastCounting;
int8_t lastcurrentStage;
int16_t lastMyPreset;
int16_t lastSpeed[nStage];
int16_t lastDuration[nStage];
bool lastFeeder[nStage];
int16_t lastFeederTime[nStage];
int16_t lastFeederOpening[nStage];
byte lastRelayState;
long lastRTC = 0;
char daysOfTheWeek[7][7] = {"Minggu", "Senin", "Selasa", "Rabu", "Kamis", "Jumat", "Sabtu"};
const char *dscMenu[maxMenu] = {
  "Start / Stop",
  "Refresh Display",
  "Preset",
  "Stage 1 Speed",
  "Stage 1 Duration",
  "Stage 1 Feeder",
  "Stage 1 Feeder Duration",
  "Stage 1 Feeder Opening",
  "Stage 2 Speed",
  "Stage 2 Duration",
  "Stage 2 Feeder",
  "Stage 2 Feeder Duration",
  "Stage 2 Feeder Opening",
  "Stage 3 Speed",
  "Stage 3 Duration",
  "Stage 3 Feeder",
  "Stage 3 Feeder Duration",
  "Stage 3 Feeder Opening",
  "Reset"
};

constexpr byte margin = 8;
constexpr byte dblMargin = margin * 2;
constexpr byte logoW = 156;
constexpr byte logoH = 56;
constexpr byte logoTop = margin;
constexpr int tengah = (DISPLAY_WIDTH * 0.5);
constexpr int middle = (DISPLAY_HEIGHT * 0.5);
constexpr int dHeight_margin = DISPLAY_HEIGHT - margin;
constexpr int dWidth_margin = DISPLAY_WIDTH - margin;
constexpr int rectW = DISPLAY_WIDTH - (margin * 2);
constexpr byte rectH = 36;
constexpr byte startSprW = 104;
constexpr byte startSprH = 41;
constexpr byte startW = 100;
constexpr byte startH = 37;
constexpr int startCenter = startSprW * 0.5;
constexpr int startLeft = DISPLAY_WIDTH - startSprW - margin;
constexpr int startTop = DISPLAY_HEIGHT - startH - dblMargin - 11;
constexpr byte ptrRad = 5;
constexpr byte ptrLeft = dblMargin + ptrRad;
constexpr int ptrRight = DISPLAY_WIDTH - ptrLeft;
constexpr byte var1 = margin + ptrLeft + ptrRad;
constexpr int var2 = DISPLAY_WIDTH - var1;
constexpr byte var3 = margin + 7;
constexpr int rtcTop = startTop + 2;
constexpr int stagegap = 121;
constexpr int stage1Top = 49;
constexpr int stage2Top = stage1Top + stagegap;
constexpr int stage3Top = stage2Top + stagegap;
constexpr byte stageRectMargin = 16;
constexpr int stage1RectTop = stage1Top + stageRectMargin;
constexpr int stage2RectTop = stage2Top + stageRectMargin;
constexpr int stage3RectTop = stage3Top + stageRectMargin;
constexpr int stageRectH = 102;
constexpr byte stageTxtMargin = 6;
constexpr byte stageColonLeft = 120;
constexpr byte stageValueLeft = stageColonLeft + 12;
constexpr byte stageUnitLeft = stageValueLeft + 55;
constexpr byte feederDurLeft = stageUnitLeft;
constexpr int feederDegLeft = 266;
constexpr int timerRectH = 58;
constexpr int timerRectTop = stage1RectTop + stageRectH - timerRectH;
constexpr int timerTop = timerRectTop + margin + 2;
constexpr int rotatingW = 56;
constexpr int rotatingY = stage2RectTop + stageRectH - rotatingW - margin;
constexpr int stage1SpeedTop = stage1RectTop + margin;
constexpr int font4Height = 26;
constexpr int stage1DurationTop = stage1SpeedTop + font4Height + stageTxtMargin;
constexpr int stage1FeederTop = stage1DurationTop + font4Height + stageTxtMargin;
constexpr int stage2SpeedTop = stage2RectTop + margin;
constexpr int stage2DurationTop = stage2SpeedTop + font4Height + stageTxtMargin;
constexpr int stage2FeederTop = stage2DurationTop + font4Height + stageTxtMargin;
constexpr int stage3SpeedTop = stage3RectTop + margin;
constexpr int stage3DurationTop = stage3SpeedTop + font4Height + stageTxtMargin;
constexpr int stage3FeederTop = stage3DurationTop + font4Height + stageTxtMargin;
constexpr int currentSpeedY = stage2SpeedTop + stageRectH - dblMargin - 5;
constexpr int currentStageY = stage3SpeedTop + stageRectH - dblMargin - 5;
constexpr int stage1SpeedPtrTop = stage1SpeedTop + 21;
constexpr int stage1DurationPtrTop = stage1DurationTop + 21;
constexpr int stage1FeederPtrTop = stage1FeederTop + 21;
constexpr int stage2SpeedPtrTop = stage2SpeedTop + 21;
constexpr int stage2DurationPtrTop = stage2DurationTop + 21;
constexpr int stage2FeederPtrTop = stage2FeederTop + 21;
constexpr int stage3SpeedPtrTop = stage3SpeedTop + 21;
constexpr int stage3DurationPtrTop = stage3DurationTop + 21;
constexpr int stage3FeederPtrTop = stage3FeederTop + 21;

bool ganjilGenap = false;
bool resetDisplay = 1;
void tftLoop() {
  if (resetDisplay) {
    digitalWrite(CSL, LOW);
    digitalWrite(CSR, LOW);
    tft.fillScreen(bgFColor);
    tft.setTextColor(TFT_WHITE, bgFColor);
    digitalWrite(CSL, HIGH);
    tft.setSwapBytes(true);
    tft.pushImage(tengah - (logoW * 0.5), logoTop, logoW, logoH, logo_small);
    tft.setSwapBytes(false);
    tft.setTextDatum(BL_DATUM);
    tft.drawString(FW_VER, margin, DISPLAY_HEIGHT, 2);
    tft.setTextDatum(MC_DATUM);
    tft.drawString("Digital Mortar Mixer", tengah, 82, 2);
    tft.fillSmoothRoundRect(margin, timerRectTop, rectW, timerRectH, 6, rectBG, bgFColor);
    tft.fillSmoothRoundRect(margin, stage2RectTop, rectW, stageRectH, 6, rectBG, bgFColor);
    tft.fillSmoothRoundRect(margin, stage3RectTop, rectW, stageRectH, 6, rectBG, bgFColor);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(TFT_WHITE, rectBG);
    tft.drawString("Timer", dblMargin, timerTop, 2);
    tft.drawString("Speed (rpm)", dblMargin, stage2SpeedTop, 2);
    tft.drawString("Stage", dblMargin, stage3SpeedTop, 2);
    digitalWrite(CSR, HIGH);
    digitalWrite(CSL, LOW);
    tft.fillSmoothRoundRect(margin, margin, rectW, rectH, 6, rectBG, bgFColor);
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(TFT_WHITE, bgFColor);
    tft.drawString("STAGE 1", tengah, stage1Top, 2);
    tft.drawString("STAGE 2", tengah, stage2Top, 2);
    tft.drawString("STAGE 3", tengah, stage3Top, 2);
    tft.fillSmoothRoundRect(margin, stage1RectTop, rectW, stageRectH, 6, rectBG, bgFColor);
    tft.fillSmoothRoundRect(margin, stage2RectTop, rectW, stageRectH, 6, rectBG, bgFColor);
    tft.fillSmoothRoundRect(margin, stage3RectTop, rectW, stageRectH, 6, rectBG, bgFColor);
    tft.setTextColor(TFT_WHITE, rectBG);
    tft.setTextDatum(TL_DATUM);
    tft.drawString("Select Preset", dblMargin, var3, 4);
    tft.drawString("Speed", dblMargin, stage1SpeedTop, 4);
    tft.drawString("Duration", dblMargin, stage1DurationTop, 4);
    tft.drawString("Feeder", dblMargin, stage1FeederTop, 4);
    tft.drawString("Speed", dblMargin, stage2SpeedTop, 4);
    tft.drawString("Duration", dblMargin, stage2DurationTop, 4);
    tft.drawString("Feeder", dblMargin, stage2FeederTop, 4);
    tft.drawString("Speed", dblMargin, stage3SpeedTop, 4);
    tft.drawString("Duration", dblMargin, stage3DurationTop, 4);
    tft.drawString("Feeder", dblMargin, stage3FeederTop, 4);
    tft.drawString(":", stageColonLeft, stage1SpeedTop, 4);
    tft.drawString("rpm", stageUnitLeft, stage1SpeedTop, 4);
    tft.drawString(":", stageColonLeft, stage1DurationTop, 4);
    tft.drawString("minute", stageUnitLeft, stage1DurationTop, 4);
    tft.drawString(":", stageColonLeft, stage1FeederTop, 4);
    tft.drawString(":", stageColonLeft, stage2SpeedTop, 4);
    tft.drawString("rpm", stageUnitLeft, stage2SpeedTop, 4);
    tft.drawString(":", stageColonLeft, stage2DurationTop, 4);
    tft.drawString("minute", stageUnitLeft, stage2DurationTop, 4);
    tft.drawString(":", stageColonLeft, stage2FeederTop, 4);
    tft.drawString(":", stageColonLeft, stage3SpeedTop, 4);
    tft.drawString("rpm", stageUnitLeft, stage3SpeedTop, 4);
    tft.drawString(":", stageColonLeft, stage3DurationTop, 4);
    tft.drawString("minute", stageUnitLeft, stage3DurationTop, 4);
    tft.drawString(":", stageColonLeft, stage3FeederTop, 4);
    digitalWrite(CSR, LOW);
    tft.fillRect(0, DISPLAY_HEIGHT - tft.fontHeight(2), DISPLAY_WIDTH, tft.fontHeight(2), TFT_BLACK);
  }

  if (resetDisplay || lastcurrentStage != currentStage) {
    lastcurrentStage = currentStage;
    digitalWrite(CSR, LOW);
    digitalWrite(CSL, HIGH);
    tft.setTextColor(TFT_WHITE, rectBG);
    tft.setTextDatum(BR_DATUM);
    tft.drawNumber(currentStage, rectW, currentStageY, 8);
    tft.setTextPadding(160);
    tft.drawNumber(speedStep[currentSpeed - 1], rectW, currentSpeedY, 8);
    tft.setTextPadding(0);
  }

  if (resetDisplay || lastMyPreset != myPreset || (lastEditMode != editMode && menu == 2)) {
    lastMyPreset = myPreset;
    digitalWrite(CSR, HIGH);
    digitalWrite(CSL, LOW);
    tft.setTextColor(editMode ? editCol : TFT_WHITE, rectBG);
    tft.setTextDatum(TR_DATUM);
    char myPresetWithLeadingZero[3];
    sprintf(myPresetWithLeadingZero, "%02d", myPreset);
    tft.drawString(myPresetWithLeadingZero, rectW, var3, 4);
  }

  if (resetDisplay || lastSpeed[0] != activeSpeed[0] || (lastEditMode != editMode && menu == 3)) {
    lastSpeed[0] = activeSpeed[0];
    digitalWrite(CSR, HIGH);
    digitalWrite(CSL, LOW);
    tft.setTextColor(editMode && menu == 3 ? editCol : TFT_WHITE, rectBG);
    tft.setTextDatum(TL_DATUM);
    tft.setTextPadding(44);
    tft.drawNumber(speedStep[activeSpeed[0] - 1], stageValueLeft, stage1SpeedTop, 4);
    tft.setTextPadding(0);
  }

  if (resetDisplay || lastSpeed[1] != activeSpeed[1] || (lastEditMode != editMode && menu == 8)) {
    lastSpeed[1] = activeSpeed[1];
    digitalWrite(CSR, HIGH);
    digitalWrite(CSL, LOW);
    tft.setTextColor(editMode && menu == 8 ? editCol : TFT_WHITE, rectBG);
    tft.setTextDatum(TL_DATUM);
    tft.setTextPadding(44);
    tft.drawNumber(speedStep[activeSpeed[1] - 1], stageValueLeft, stage2SpeedTop, 4);
    tft.setTextPadding(0);
  }

  if (resetDisplay || lastSpeed[2] != activeSpeed[2] || (lastEditMode != editMode && menu == 13)) {
    lastSpeed[2] = activeSpeed[2];
    digitalWrite(CSR, HIGH);
    digitalWrite(CSL, LOW);
    tft.setTextColor(editMode && menu == 13 ? editCol : TFT_WHITE, rectBG);
    tft.setTextDatum(TL_DATUM);
    tft.setTextPadding(44);
    tft.drawNumber(speedStep[activeSpeed[2] - 1], stageValueLeft, stage3SpeedTop, 4);
    tft.setTextPadding(0);
  }

  if (resetDisplay || lastDuration[0] != activeDuration[0] || (lastEditMode != editMode && menu == 4)) {
    lastDuration[0] = activeDuration[0];
    digitalWrite(CSR, HIGH);
    digitalWrite(CSL, LOW);
    tft.setTextColor(editMode && menu == 4 ? editCol : TFT_WHITE, rectBG);
    tft.setTextDatum(TL_DATUM);
    tft.setTextPadding(44);
    tft.drawNumber(activeDuration[0], stageValueLeft, stage1DurationTop, 4);
    tft.setTextPadding(0);
  }

  if (resetDisplay || lastDuration[1] != activeDuration[1] || (lastEditMode != editMode && menu == 9)) {
    lastDuration[1] = activeDuration[1];
    digitalWrite(CSR, HIGH);
    digitalWrite(CSL, LOW);
    tft.setTextColor(editMode && menu == 9 ? editCol : TFT_WHITE, rectBG);
    tft.setTextDatum(TL_DATUM);
    tft.setTextPadding(44);
    tft.drawNumber(activeDuration[1], stageValueLeft, stage2DurationTop, 4);
    tft.setTextPadding(0);
  }

  if (resetDisplay || lastDuration[2] != activeDuration[2] || (lastEditMode != editMode && menu == 14)) {
    lastDuration[2] = activeDuration[2];
    digitalWrite(CSR, HIGH);
    digitalWrite(CSL, LOW);
    tft.setTextColor(editMode && menu == 14 ? editCol : TFT_WHITE, rectBG);
    tft.setTextDatum(TL_DATUM);
    tft.setTextPadding(44);
    tft.drawNumber(activeDuration[2], stageValueLeft, stage3DurationTop, 4);
    tft.setTextPadding(0);
  }

  if (resetDisplay || lastFeeder[0] != activeFeeder[0] || (lastEditMode != editMode && menu == 5)) {
    lastFeeder[0] = activeFeeder[0];
    digitalWrite(CSR, HIGH);
    digitalWrite(CSL, LOW);
    tft.setTextColor(editMode && menu == 5 ? editCol : TFT_WHITE, rectBG);
    tft.setTextDatum(TL_DATUM);
    tft.setTextPadding(44);
    tft.drawString(activeFeeder[0] ? "on" : "off", stageValueLeft, stage1FeederTop, 4);
    tft.setTextPadding(0);
  }

  if (resetDisplay || lastFeeder[1] != activeFeeder[1] || (lastEditMode != editMode && menu == 10)) {
    lastFeeder[1] = activeFeeder[1];
    digitalWrite(CSR, HIGH);
    digitalWrite(CSL, LOW);
    tft.setTextColor(editMode && menu == 10 ? editCol : TFT_WHITE, rectBG);
    tft.setTextDatum(TL_DATUM);
    tft.setTextPadding(44);
    tft.drawString(activeFeeder[1] ? "on" : "off", stageValueLeft, stage2FeederTop, 4);
    tft.setTextPadding(0);
  }

  if (resetDisplay || lastFeeder[2] != activeFeeder[2] || (lastEditMode != editMode && menu == 15)) {
    lastFeeder[2] = activeFeeder[2];
    digitalWrite(CSR, HIGH);
    digitalWrite(CSL, LOW);
    tft.setTextColor(editMode && menu == 15 ? editCol : TFT_WHITE, rectBG);
    tft.setTextDatum(TL_DATUM);
    tft.setTextPadding(44);
    tft.drawString(activeFeeder[2] ? "on" : "off", stageValueLeft, stage3FeederTop, 4);
    tft.setTextPadding(0);
  }

  if (resetDisplay || lastFeederTime[0] != activeFeederTime[0] || (lastEditMode != editMode && menu == 6)) {
    lastFeederTime[0] = activeFeederTime[0];
    digitalWrite(CSR, HIGH);
    digitalWrite(CSL, LOW);
    tft.setTextColor(editMode && menu == 6 ? editCol : TFT_WHITE, rectBG);
    tft.setTextDatum(TL_DATUM);
    tft.setTextPadding(44);
    char tmp[4];
    sprintf(tmp, "%02ds", activeFeederTime[0]);
    tft.drawString(tmp, stageUnitLeft, stage1FeederTop, 4);
    tft.setTextPadding(0);
  }

  if (resetDisplay || lastFeederTime[1] != activeFeederTime[1] || (lastEditMode != editMode && menu == 11)) {
    lastFeederTime[1] = activeFeederTime[1];
    digitalWrite(CSR, HIGH);
    digitalWrite(CSL, LOW);
    tft.setTextColor(editMode && menu == 11 ? editCol : TFT_WHITE, rectBG);
    tft.setTextDatum(TL_DATUM);
    tft.setTextPadding(44);
    char tmp[4];
    sprintf(tmp, "%02ds", activeFeederTime[1]);
    tft.drawString(tmp, stageUnitLeft, stage2FeederTop, 4);
    tft.setTextPadding(0);
  }

  if (resetDisplay || lastFeederTime[2] != activeFeederTime[2] || (lastEditMode != editMode && menu == 16)) {
    lastFeederTime[2] = activeFeederTime[2];
    digitalWrite(CSR, HIGH);
    digitalWrite(CSL, LOW);
    tft.setTextColor(editMode && menu == 16 ? editCol : TFT_WHITE, rectBG);
    tft.setTextDatum(TL_DATUM);
    tft.setTextPadding(44);
    char tmp[4];
    sprintf(tmp, "%02ds", activeFeederTime[2]);
    tft.drawString(tmp, stageUnitLeft, stage3FeederTop, 4);
    tft.setTextPadding(0);
  }

  if (resetDisplay || lastFeederOpening[0] != activeFeederOpening[0] || (lastEditMode != editMode && menu == 7)) {
    lastFeederOpening[0] = activeFeederOpening[0];
    digitalWrite(CSR, HIGH);
    digitalWrite(CSL, LOW);
    tft.setTextColor(editMode && menu == 7 ? editCol : TFT_WHITE, rectBG);
    tft.setTextDatum(TL_DATUM);
    tft.setTextPadding(44);
    char tmp[4];
    sprintf(tmp, "%02d`", activeFeederOpening[0]);
    tft.drawString(tmp, feederDegLeft, stage1FeederTop, 4);
    tft.setTextPadding(0);
  }

  if (resetDisplay || lastFeederOpening[1] != activeFeederOpening[1] || (lastEditMode != editMode && menu == 12)) {
    lastFeederOpening[1] = activeFeederOpening[1];
    digitalWrite(CSR, HIGH);
    digitalWrite(CSL, LOW);
    tft.setTextColor(editMode && menu == 12 ? editCol : TFT_WHITE, rectBG);
    tft.setTextDatum(TL_DATUM);
    tft.setTextPadding(44);
    char tmp[4];
    sprintf(tmp, "%02d`", activeFeederOpening[1]);
    tft.drawString(tmp, feederDegLeft, stage2FeederTop, 4);
    tft.setTextPadding(0);
  }

  if (resetDisplay || lastFeederOpening[2] != activeFeederOpening[2] || (lastEditMode != editMode && menu == 17)) {
    lastFeederOpening[2] = activeFeederOpening[2];
    digitalWrite(CSR, HIGH);
    digitalWrite(CSL, LOW);
    tft.setTextColor(editMode && menu == 17 ? editCol : TFT_WHITE, rectBG);
    tft.setTextDatum(TL_DATUM);
    tft.setTextPadding(44);
    char tmp[4];
    sprintf(tmp, "%02d`", activeFeederOpening[2]);
    tft.drawString(tmp, feederDegLeft, stage3FeederTop, 4);
    tft.setTextPadding(0);
  }

  if (resetDisplay || lastTimerMillis != timerMillis || lastCounting != counting) {
    lastTimerMillis = timerMillis;
    digitalWrite(CSR, LOW);
    digitalWrite(CSL, HIGH);
    char rntm[14];
    long detik=(timerMillis/1000)%60, menit=((timerMillis/(1000*60))%60), jam=(timerMillis/(1000*60*60))%24;
    sprintf(rntm,"%02ld:%02ld:%02ld",jam,menit,detik);
    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(TFT_WHITE, rectBG);
    tft.drawString(rntm, rectW, timerTop, 6);
    if (counting) {
      tft.setSwapBytes(true);
      tft.pushImage(dblMargin, rotatingY, rotatingW, rotatingW, ganjilGenap ? rotating : rotating2);
      tft.setSwapBytes(false);
      ganjilGenap = !ganjilGenap;
    }
    else {
      tft.fillRect(dblMargin, rotatingY, rotatingW, rotatingW, rectBG);
    }
  }

  if (resetDisplay || lastRTC != curRTC) {
    lastRTC = curRTC;
    digitalWrite(CSR, LOW);
    digitalWrite(CSL, HIGH);
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(TFT_WHITE, bgFColor);
    tft.drawString(rtcJam, tengah, rtcTop, 6);
    tft.setTextDatum(BR_DATUM);
    tft.setTextPadding(DISPLAY_WIDTH);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(rtcTgl, dWidth_margin, DISPLAY_HEIGHT, 2);
    tft.setTextPadding(0);
  }

  if (resetDisplay || lastCounting != counting || lastMenu != menu) {
    lastCounting = counting;
    digitalWrite(CSR, HIGH);
    digitalWrite(CSL, LOW);
    spr.createSprite(startSprW, startSprH);
    spr.fillSprite(bgFColor);
    spr.setTextDatum(TC_DATUM);
    spr.setTextColor(TFT_WHITE);
    spr.fillSmoothRoundRect(2, 2, startW, startH, 5, editState(0), bgFColor);
    spr.drawString(counting ? "STOP" : "START", startCenter, 11, 4);
    spr.pushSprite(startLeft, startTop);
    spr.deleteSprite();
  }

  if (resetDisplay || lastMenu != menu || lastEditMode != editMode) {
    lastMenu = menu;
    lastEditMode = editMode;
    digitalWrite(CSR, HIGH);
    digitalWrite(CSL, LOW);
    tft.fillRect(290, 36, 14, 3, editState(2));
    tft.fillRect(stageValueLeft, stage1SpeedPtrTop, 14, 3, editState(3));
    tft.fillRect(stageValueLeft, stage1DurationPtrTop, 14, 3, editState(4));
    tft.fillRect(stageValueLeft, stage1FeederPtrTop, 14, 3, editState(5));
    tft.fillRect(feederDurLeft, stage1FeederPtrTop, 14, 3, editState(6));
    tft.fillRect(feederDegLeft, stage1FeederPtrTop, 14, 3, editState(7));
    tft.fillRect(stageValueLeft, stage2SpeedPtrTop, 14, 3, editState(8));
    tft.fillRect(stageValueLeft, stage2DurationPtrTop, 14, 3, editState(9));
    tft.fillRect(stageValueLeft, stage2FeederPtrTop, 14, 3, editState(10));
    tft.fillRect(feederDurLeft, stage2FeederPtrTop, 14, 3, editState(11));
    tft.fillRect(feederDegLeft, stage2FeederPtrTop, 14, 3, editState(12));
    tft.fillRect(stageValueLeft, stage3SpeedPtrTop, 14, 3, editState(13));
    tft.fillRect(stageValueLeft, stage3DurationPtrTop, 14, 3, editState(14));
    tft.fillRect(stageValueLeft, stage3FeederPtrTop, 14, 3, editState(15));
    tft.fillRect(feederDurLeft, stage3FeederPtrTop, 14, 3, editState(16));
    tft.fillRect(feederDegLeft, stage3FeederPtrTop, 14, 3, editState(17));
    spr.createSprite(startSprW, startSprH);
    spr.fillSprite(bgFColor);
    spr.setTextDatum(TC_DATUM);
    spr.setTextColor(TFT_WHITE);
    spr.fillSmoothRoundRect(2, 2, startW, startH, 5, editState(18), bgFColor);
    spr.drawString("RESET", startCenter, 11, 4);
    spr.pushSprite(margin, startTop);
    spr.deleteSprite();
    tft.setTextDatum(BL_DATUM);
    tft.setTextPadding(DISPLAY_WIDTH);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(dscMenu[menu], margin, DISPLAY_HEIGHT, 2);
    tft.setTextPadding(0);
  }

  resetDisplay = 0;
}
