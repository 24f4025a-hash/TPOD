#define LGFX_USE_V1

#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <Wire.h>
#include <M5PM1.h>
#include <NimBLEDevice.h>
#include <cstring>
#include <ctype.h>
#include <esp_err.h>
#include <nvs.h>
#include <nvs_flash.h>
#include <math.h>

#ifndef TFT_RST_PIN
#define TFT_RST_PIN 8
#endif

#ifndef TFT_CS_PIN
#define TFT_CS_PIN 7
#endif

#ifndef TFT_DC_PIN
#define TFT_DC_PIN 4
#endif

#ifndef TFT_MOSI_PIN
#define TFT_MOSI_PIN 5
#endif

#ifndef TFT_SCLK_PIN
#define TFT_SCLK_PIN 6
#endif

#ifndef TFT_BLK_PIN
#define TFT_BLK_PIN 9
#endif

#ifndef TFT_BLK_ACTIVE
#define TFT_BLK_ACTIVE 1
#endif

#ifndef BUTTON_PREV_PIN
#define BUTTON_PREV_PIN 1
#endif

#ifndef BUTTON_NEXT_PIN
#define BUTTON_NEXT_PIN 2
#endif

#ifndef BUTTON_CLEAR_PIN
#define BUTTON_CLEAR_PIN 3
#endif

#ifndef TFT_WIDTH
#define TFT_WIDTH 128
#endif

#ifndef TFT_HEIGHT
#define TFT_HEIGHT 160
#endif

#ifndef TFT_ROTATION
#define TFT_ROTATION 1
#endif

#ifndef TFT_SPI_WRITE_HZ
#define TFT_SPI_WRITE_HZ 1000000
#endif

#ifndef TFT_INVERT
#define TFT_INVERT 0
#endif

#ifndef TFT_RGB_ORDER
#define TFT_RGB_ORDER 0
#endif

#ifndef RUN_LCD_SELF_TEST
#define RUN_LCD_SELF_TEST 0
#endif

#ifndef TFT_MEMORY_WIDTH
#define TFT_MEMORY_WIDTH TFT_WIDTH
#endif

#ifndef TFT_MEMORY_HEIGHT
#define TFT_MEMORY_HEIGHT TFT_HEIGHT
#endif

#ifndef TFT_OFFSET_X
#define TFT_OFFSET_X 0
#endif

#ifndef TFT_OFFSET_Y
#define TFT_OFFSET_Y 0
#endif

class LGFX_StampS3BatTft : public lgfx::LGFX_Device {
#if defined(DISPLAY_GC9A01)
  lgfx::Panel_GC9A01 panel_;
#elif defined(DISPLAY_ST7789)
  lgfx::Panel_ST7789 panel_;
#elif defined(DISPLAY_ST7735)
  lgfx::Panel_ST7735 panel_;
#else
  lgfx::Panel_ST7735S panel_;
#endif
  lgfx::Bus_SPI bus_;

 public:
  LGFX_StampS3BatTft() {
    {
      auto cfg = bus_.config();
      cfg.spi_host = SPI2_HOST;
      cfg.spi_mode = 0;
      cfg.freq_write = TFT_SPI_WRITE_HZ;
      cfg.freq_read = 16000000;
      cfg.spi_3wire = false;
      cfg.use_lock = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk = TFT_SCLK_PIN;
      cfg.pin_mosi = TFT_MOSI_PIN;
      cfg.pin_miso = -1;
      cfg.pin_dc = TFT_DC_PIN;
      bus_.config(cfg);
      panel_.setBus(&bus_);
    }

    {
      auto cfg = panel_.config();
      cfg.pin_cs = TFT_CS_PIN;
      cfg.pin_rst = TFT_RST_PIN;
      cfg.pin_busy = -1;
      cfg.panel_width = TFT_WIDTH;
      cfg.panel_height = TFT_HEIGHT;
      cfg.memory_width = TFT_MEMORY_WIDTH;
      cfg.memory_height = TFT_MEMORY_HEIGHT;
      cfg.offset_x = TFT_OFFSET_X;
      cfg.offset_y = TFT_OFFSET_Y;
      cfg.offset_rotation = 0;
#if defined(DISPLAY_GC9A01)
      cfg.dummy_read_pixel = 16;
#else
      cfg.dummy_read_pixel = 8;
#endif
      cfg.dummy_read_bits = 1;
      cfg.readable = false;
      cfg.invert = TFT_INVERT != 0;
      cfg.rgb_order = TFT_RGB_ORDER != 0;
      cfg.dlen_16bit = false;
      cfg.bus_shared = false;
      panel_.config(cfg);
    }

    setPanel(&panel_);
  }
};

namespace {
constexpr char kDeviceName[] = "M5STAMPS3BAT-LCD";
constexpr char kServiceUuid[] = "6e400001-b5a3-f393-e0a9-e50e24dcca9e";
constexpr char kRxCharacteristicUuid[] = "6e400002-b5a3-f393-e0a9-e50e24dcca9e";
constexpr char kTxCharacteristicUuid[] = "6e400003-b5a3-f393-e0a9-e50e24dcca9e";
constexpr size_t kMaxMessageBytes = 360;
constexpr int32_t kRectHeaderHeight = 22;
constexpr int32_t kMargin = 6;
constexpr int32_t kRoundSafeWidth = 172;
constexpr int32_t kRoundSafeHeight = 164;
constexpr int32_t kRoundSafeTop = 38;
constexpr int32_t kRoundHeaderHeight = 24;
constexpr int32_t kPromptWidth = 18;
constexpr char kTpodShardPrefix[] = "TPODSHARD|";
constexpr char kTpodLanguagePrefix[] = "TPODLANG|";
constexpr char kPrefsNamespace[] = "tpodshard";
constexpr char kPrefsStateKey[] = "state";
constexpr char kPrefsDeadlineKey[] = "deadline";
constexpr char kPrefsTaskKey[] = "task";
constexpr char kPrefsLanguageKey[] = "lang";
constexpr int32_t kFaceCols = 20;
constexpr int32_t kFaceRows = 14;
constexpr int32_t kFaceCell = 3;
constexpr int32_t kFaceX = (240 - kFaceCols * kFaceCell) / 2;
constexpr int32_t kFaceY = 2;
constexpr int32_t kConsoleTop = 40;
constexpr int32_t kConsoleBottom = 66;
constexpr int32_t kTaskTop = 76;
constexpr int32_t kTaskBottom = 232;
constexpr unsigned long kTransientStatusMs = 2000;
constexpr unsigned long kDisplayIdleSleepMs = 30000;
constexpr char kTaskIdSeparator = '\x1f';

LGFX_StampS3BatTft tft;
M5PM1 pm1;
NimBLECharacteristic *txCharacteristic = nullptr;

portMUX_TYPE pendingMux = portMUX_INITIALIZER_UNLOCKED;
char pendingText[kMaxMessageBytes + 1] = "";
bool hasPendingText = false;
bool hasReceivedText = false;

char displayText[kMaxMessageBytes + 1] = "Ready";
char shardState[16] = "ready";
char shardLanguage[4] = "ja";
char shardPriority[12] = "";
char shardDeadline[40] = "";
char shardStatus[kMaxMessageBytes + 1] = ">READY";
char shardTask[kMaxMessageBytes + 1] = "タスク待機中";
unsigned long lastHeartbeatAt = 0;
bool shardScreenActive = false;
char renderedShardBody[kMaxMessageBytes + 1] = "";
char renderedShardState[16] = "";
char renderedConsoleText[kMaxMessageBytes + 2] = "";
char savedShardTask[kMaxMessageBytes + 1] = "";
char savedShardDeadline[40] = "";
char savedShardState[16] = "";
char savedShardLanguage[4] = "";
uint8_t shardFaceFrame = 0;
unsigned long nextShardFaceAt = 0;
bool hasStoredShard = false;
bool bleClientConnected = false;
bool pm1Ready = false;
int selectedTaskIndex = 0;
int renderedSelectedTaskIndex = -1;
int32_t renderedConsoleScroll = -1;
bool renderedFaceGrid[kFaceRows][kFaceCols] = {};
bool hasRenderedFaceGrid = false;
bool buttonPrevLast = false;
bool buttonNextLast = false;
bool buttonClearLast = false;
unsigned long buttonPrevChangedAt = 0;
unsigned long buttonNextChangedAt = 0;
unsigned long buttonClearChangedAt = 0;
unsigned long nextConsoleScrollAt = 0;
unsigned long transientStatusReadyAt = 0;
unsigned long lastDisplayActivityAt = 0;
bool displaySleeping = false;

void saveShardSnapshot();
void drawShardScreen();
void drawDisplay();
void recordDisplayActivity(bool redrawOnWake);

int32_t i32Max(int32_t a, int32_t b) {
  return a > b ? a : b;
}

int32_t i32Min(int32_t a, int32_t b) {
  return a < b ? a : b;
}

bool shardEnglishMode() {
  return strcmp(shardLanguage, "en") == 0;
}

const char *defaultTaskText() {
  return shardEnglishMode() ? "WAITING FOR TASKS" : "タスク待機中";
}

const char *localizedText(const char *jaText, const char *enText) {
  return shardEnglishMode() ? enText : jaText;
}

bool isWaitingTaskText(const char *text) {
  return text == nullptr || text[0] == '\0' ||
         strcmp(text, "タスク待機中") == 0 ||
         strcmp(text, "Waiting for tasks") == 0 ||
         strcmp(text, "WAITING FOR TASKS") == 0;
}

void applyLanguageFromState() {
  char *sep = strchr(shardState, ':');
  if (sep == nullptr) {
    return;
  }
  *sep = '\0';
  const char *lang = sep + 1;
  if (strcmp(lang, "en") == 0 || strcmp(lang, "ja") == 0) {
    strncpy(shardLanguage, lang, sizeof(shardLanguage));
    shardLanguage[sizeof(shardLanguage) - 1] = '\0';
  }
  if (shardState[0] == '\0') {
    strncpy(shardState, "idle", sizeof(shardState));
    shardState[sizeof(shardState) - 1] = '\0';
  }
}

bool parseTpodLanguage(const char *message) {
  const size_t prefixLen = strlen(kTpodLanguagePrefix);
  if (message == nullptr || strncmp(message, kTpodLanguagePrefix, prefixLen) != 0) {
    return false;
  }
  const char *language = message + prefixLen;
  if (strcmp(language, "en") != 0 && strcmp(language, "ja") != 0) {
    return true;
  }
  if (strcmp(shardLanguage, language) == 0) {
    return true;
  }

  const bool replaceWaitingText = isWaitingTaskText(shardTask);
  strncpy(shardLanguage, language, sizeof(shardLanguage));
  shardLanguage[sizeof(shardLanguage) - 1] = '\0';
  if (replaceWaitingText) {
    strncpy(shardTask, defaultTaskText(), sizeof(shardTask));
    shardTask[sizeof(shardTask) - 1] = '\0';
  }
  shardScreenActive = true;
  Serial.printf("TPOD language changed: %s\n", shardLanguage);
  return true;
}

uint16_t terminalGreen() {
  return tft.color565(60, 255, 110);
}

uint16_t dimGreen() {
  return tft.color565(26, 150, 65);
}

uint16_t amber() {
  return tft.color565(255, 196, 68);
}

uint16_t orange() {
  return tft.color565(255, 112, 55);
}

uint16_t red() {
  return tft.color565(255, 70, 85);
}

uint16_t backgroundColor() {
  return TFT_BLACK;
}

void setDisplayPowerEnabled(bool enabled) {
  const int activeLevel = TFT_BLK_ACTIVE ? HIGH : LOW;
  const int inactiveLevel = activeLevel == HIGH ? LOW : HIGH;
  if (enabled) {
    tft.wakeup();
    tft.setBrightness(255);
    digitalWrite(TFT_BLK_PIN, activeLevel);
  } else {
    tft.setBrightness(0);
    digitalWrite(TFT_BLK_PIN, inactiveLevel);
    tft.sleep();
  }
}

int32_t safeX() {
#if defined(DISPLAY_GC9A01)
  return (tft.width() - kRoundSafeWidth) / 2;
#else
  return 0;
#endif
}

int32_t safeY() {
#if defined(DISPLAY_GC9A01)
  return kRoundSafeTop;
#else
  return 0;
#endif
}

int32_t safeWidth() {
#if defined(DISPLAY_GC9A01)
  return kRoundSafeWidth;
#else
  return tft.width();
#endif
}

int32_t safeHeight() {
#if defined(DISPLAY_GC9A01)
  return kRoundSafeHeight;
#else
  return tft.height();
#endif
}

int32_t headerHeight() {
#if defined(DISPLAY_GC9A01)
  return kRoundHeaderHeight;
#else
  return kRectHeaderHeight;
#endif
}

int32_t contentInset() {
#if defined(DISPLAY_GC9A01)
  return 8;
#else
  return kMargin;
#endif
}

int32_t bodyTop() {
  return safeY() + headerHeight() + 10;
}

int32_t bodyHeight() {
  return safeY() + safeHeight() - bodyTop() - contentInset();
}

size_t utf8CharLength(const char *text, size_t remaining) {
  if (remaining == 0) {
    return 0;
  }

  const uint8_t lead = static_cast<uint8_t>(text[0]);
  size_t length = 1;
  if ((lead & 0xE0) == 0xC0) {
    length = 2;
  } else if ((lead & 0xF0) == 0xE0) {
    length = 3;
  } else if ((lead & 0xF8) == 0xF0) {
    length = 4;
  }

  return length <= remaining ? length : 1;
}

void copyPrintableUtf8(char *destination, const uint8_t *source, size_t length) {
  size_t out = 0;
  for (size_t i = 0; i < length && out < kMaxMessageBytes; ++i) {
    const uint8_t c = source[i];
    if (c == '\r') {
      continue;
    }
    if (c == '\n') {
      destination[out++] = '\n';
      continue;
    }
    if (c == static_cast<uint8_t>(kTaskIdSeparator)) {
      destination[out++] = kTaskIdSeparator;
      continue;
    }
    if (c == '\t') {
      destination[out++] = ' ';
      continue;
    }
    if (c >= 0x20) {
      destination[out++] = static_cast<char>(c);
    }
  }
  destination[out] = '\0';
}

void queueMessage(const uint8_t *data, size_t length) {
  char local[kMaxMessageBytes + 1];
  copyPrintableUtf8(local, data, length);

  portENTER_CRITICAL(&pendingMux);
  strncpy(pendingText, local, sizeof(pendingText));
  pendingText[kMaxMessageBytes] = '\0';
  hasPendingText = true;
  hasReceivedText = true;
  portEXIT_CRITICAL(&pendingMux);
}

bool hasMessageState() {
  portENTER_CRITICAL(&pendingMux);
  const bool result = hasPendingText || hasReceivedText;
  portEXIT_CRITICAL(&pendingMux);
  return result;
}

void applyTerminalTextStyle() {
  tft.setFont(&fonts::efontJA_16);
  tft.setTextSize(1);
  tft.setTextWrap(true, false);
  tft.setTextColor(terminalGreen(), backgroundColor());
}

void drawHeader(const char *label) {
  const int32_t x = safeX() + contentInset();
  const int32_t y = safeY();
  const int32_t w = safeWidth() - contentInset() * 2;

  tft.fillRect(safeX(), y, safeWidth(), headerHeight(), backgroundColor());
  tft.drawFastHLine(x, y + headerHeight() - 1, w, dimGreen());
  tft.setFont(&fonts::efontJA_12);
  tft.setTextSize(1);
  tft.setTextWrap(false, false);
  tft.setTextColor(dimGreen(), backgroundColor());
  tft.setCursor(x, y + 6);
  tft.print(label);
}

void drawPrompt() {
  const int32_t x = safeX() + contentInset();
  tft.setFont(&fonts::efontJA_16);
  tft.setTextSize(1);
  tft.setTextWrap(false, false);
  tft.setTextColor(dimGreen(), backgroundColor());
  tft.setCursor(x, bodyTop());
  tft.print("> ");
}

void drawWrappedUtf8(const char *text, int32_t x, int32_t y, int32_t width, int32_t height) {
  const size_t length = strlen(text);
  size_t index = 0;
  int32_t cursorX = x;
  int32_t cursorY = y;
  const int32_t lineHeight = tft.fontHeight() + 2;

  tft.setClipRect(x, y, width, height);
  while (index < length && cursorY + lineHeight <= y + height) {
    char glyph[5] = {};
    const size_t glyphLength = utf8CharLength(text + index, length - index);
    memcpy(glyph, text + index, glyphLength);

    int32_t glyphWidth = tft.textWidth(glyph);
    if (glyphWidth <= 0) {
      glyphWidth = 8;
    }

    if (cursorX > x && cursorX + glyphWidth > x + width) {
      cursorX = x;
      cursorY += lineHeight;
      if (cursorY + lineHeight > y + height) {
        break;
      }
    }

    tft.setCursor(cursorX, cursorY);
    tft.print(glyph);
    cursorX += glyphWidth;
    index += glyphLength;
  }
  tft.clearClipRect();
}

int32_t roundBandX(int32_t y, int32_t lineHeight) {
#if defined(DISPLAY_GC9A01)
  const float cx = (tft.width() - 1) * 0.5f;
  const float cy = (tft.height() - 1) * 0.5f;
  const float radius = min(tft.width(), tft.height()) * 0.5f - 8.0f;
  const float yy = (y + lineHeight * 0.5f) - cy;
  float half = 0.0f;
  const float inside = radius * radius - yy * yy;
  if (inside > 0.0f) {
    half = sqrtf(inside);
  }
  const int32_t x = static_cast<int32_t>(cx - half) + 4;
  return i32Max(4, x);
#else
  return kMargin;
#endif
}

int32_t roundBandWidth(int32_t y, int32_t lineHeight) {
#if defined(DISPLAY_GC9A01)
  const float cx = (tft.width() - 1) * 0.5f;
  const float cy = (tft.height() - 1) * 0.5f;
  const float radius = min(tft.width(), tft.height()) * 0.5f - 8.0f;
  const float yy = (y + lineHeight * 0.5f) - cy;
  float half = 0.0f;
  const float inside = radius * radius - yy * yy;
  if (inside > 0.0f) {
    half = sqrtf(inside);
  }
  const int32_t x = i32Max(4, static_cast<int32_t>(cx - half) + 4);
  const int32_t right = i32Min(tft.width() - 4, static_cast<int32_t>(cx + half) - 4);
  return i32Max(8, right - x);
#else
  return tft.width() - kMargin * 2;
#endif
}

void drawRoundWrappedUtf8(const char *text, int32_t y, int32_t bottom) {
  const size_t length = strlen(text);
  size_t index = 0;
  int32_t cursorY = y;
  const int32_t lineHeight = tft.fontHeight() + 2;
  int32_t lineX = roundBandX(cursorY, lineHeight);
  int32_t lineWidth = roundBandWidth(cursorY, lineHeight);
  int32_t cursorX = lineX;

  tft.setClipRect(0, y, tft.width(), bottom - y);
  while (index < length && cursorY + lineHeight <= bottom) {
    if (text[index] == '\n') {
      cursorY += lineHeight;
      if (cursorY + lineHeight > bottom) {
        break;
      }
      lineX = roundBandX(cursorY, lineHeight);
      lineWidth = roundBandWidth(cursorY, lineHeight);
      cursorX = lineX;
      ++index;
      continue;
    }

    char glyph[5] = {};
    const size_t glyphLength = utf8CharLength(text + index, length - index);
    memcpy(glyph, text + index, glyphLength);

    int32_t glyphWidth = tft.textWidth(glyph);
    if (glyphWidth <= 0) {
      glyphWidth = 8;
    }

    if (cursorX > lineX && cursorX + glyphWidth > lineX + lineWidth) {
      cursorY += lineHeight;
      if (cursorY + lineHeight > bottom) {
        break;
      }
      lineX = roundBandX(cursorY, lineHeight);
      lineWidth = roundBandWidth(cursorY, lineHeight);
      cursorX = lineX;
    }

    tft.setCursor(cursorX, cursorY);
    tft.print(glyph);
    cursorX += glyphWidth;
    index += glyphLength;
  }
  tft.clearClipRect();
}

bool stateEquals(const char *state, const char *candidate) {
  return strcmp(state, candidate) == 0;
}

uint16_t shardColor() {
  return terminalGreen();
}

bool faceStateIs(const char *candidate) {
  return stateEquals(shardState, candidate);
}

bool isIdleFace() {
  return faceStateIs("idle") || faceStateIs("ready");
}

int faceFrameCount() {
  if (faceStateIs("talk")) {
    return 4;
  }
  if (faceStateIs("rec")) {
    return 12;
  }
  if (faceStateIs("send")) {
    return 6;
  }
  if (faceStateIs("transcribe")) {
    return 4;
  }
  if (faceStateIs("search") || faceStateIs("work")) {
    return 18;
  }
  if (faceStateIs("write")) {
    return 42;
  }
  if (faceStateIs("cancel") || faceStateIs("error")) {
    return 25;
  }
  return 12;
}

uint32_t faceFrameInterval() {
  if (faceStateIs("talk") || faceStateIs("write") || faceStateIs("transcribe")) {
    return 100;
  }
  if (faceStateIs("rec") || faceStateIs("send") || faceStateIs("search") || faceStateIs("work")) {
    return 125;
  }
  if (faceStateIs("cancel") || faceStateIs("error")) {
    return 33;
  }
  return 166;
}

void clearFaceGrid(bool grid[kFaceRows][kFaceCols]) {
  for (int y = 0; y < kFaceRows; ++y) {
    for (int x = 0; x < kFaceCols; ++x) {
      grid[y][x] = false;
    }
  }
}

void plotFacePixel(bool grid[kFaceRows][kFaceCols], int x, int y) {
  if (x >= 0 && x < kFaceCols && y >= 0 && y < kFaceRows) {
    grid[y][x] = true;
  }
}

void plotFaceHLine(bool grid[kFaceRows][kFaceCols], int y, int x1, int x2) {
  for (int x = x1; x <= x2; ++x) {
    plotFacePixel(grid, x, y);
  }
}

void plotIdleEyes(bool grid[kFaceRows][kFaceCols]) {
  plotFaceHLine(grid, 4, 2, 6);
  plotFaceHLine(grid, 4, 13, 17);
}

void plotGlasses(bool grid[kFaceRows][kFaceCols]) {
  plotFaceHLine(grid, 2, 1, 7);
  plotFaceHLine(grid, 6, 1, 7);
  for (int y = 3; y <= 5; ++y) {
    plotFacePixel(grid, 1, y);
    plotFacePixel(grid, 7, y);
  }
  for (int x = 8; x <= 11; ++x) {
    plotFacePixel(grid, x, 4);
  }
  plotFaceHLine(grid, 2, 12, 18);
  plotFaceHLine(grid, 6, 12, 18);
  for (int y = 3; y <= 5; ++y) {
    plotFacePixel(grid, 12, y);
    plotFacePixel(grid, 18, y);
  }
}

void plotMouthClosed(bool grid[kFaceRows][kFaceCols]) {
  plotFaceHLine(grid, 9, 5, 14);
}

void plotMouthOpen(bool grid[kFaceRows][kFaceCols]) {
  plotFaceHLine(grid, 9, 5, 14);
  plotFacePixel(grid, 5, 10);
  plotFacePixel(grid, 14, 10);
  plotFacePixel(grid, 5, 11);
  plotFacePixel(grid, 14, 11);
  plotFaceHLine(grid, 12, 5, 14);
}

void plotMouthSmall(bool grid[kFaceRows][kFaceCols]) {
  plotFaceHLine(grid, 9, 5, 14);
  plotFacePixel(grid, 5, 10);
  plotFacePixel(grid, 14, 10);
  plotFaceHLine(grid, 11, 5, 14);
}

void plotMouthFlat(bool grid[kFaceRows][kFaceCols]) {
  plotFacePixel(grid, 5, 9);
  plotFacePixel(grid, 6, 9);
  plotFacePixel(grid, 13, 9);
  plotFacePixel(grid, 14, 9);
  for (int x = 7; x <= 12; ++x) {
    plotFacePixel(grid, x, 10);
  }
}

void spiralPoint(int idx, int &x, int &y) {
  bool seen[5][5] = {};
  x = 0;
  y = 0;
  int dx = 1;
  int dy = 0;

  for (int step = 0; step < 25; ++step) {
    if (step == idx) {
      return;
    }
    seen[y][x] = true;
    int nx = x + dx;
    int ny = y + dy;
    if (nx < 0 || nx >= 5 || ny < 0 || ny >= 5 || seen[ny][nx]) {
      int oldDx = dx;
      dx = -dy;
      dy = oldDx;
    }
    x += dx;
    y += dy;
  }
}

void plotPencilPoint(bool grid[kFaceRows][kFaceCols], int tx, int ty, int dx, int dy) {
  plotFacePixel(grid, tx + dx, ty + dy);
}

void plotPencil(bool grid[kFaceRows][kFaceCols], int tx, int ty, int pose) {
  int yShift = pose == 2 ? -1 : 0;
  for (int t = 5; t < 10; ++t) {
    plotPencilPoint(grid, tx, ty + yShift, -t + 1, -t - 1);
    plotPencilPoint(grid, tx, ty + yShift, -t, -t);
    plotPencilPoint(grid, tx, ty + yShift, -t - 1, -t + 1);
  }

  const int base[][2] = {
      {-4, -6}, {-3, -5}, {-2, -3}, {-1, -2},
      {-6, -4}, {-5, -3}, {-3, -2}, {-2, -1}};
  for (const auto &point : base) {
    plotPencilPoint(grid, tx, ty + yShift, point[0], point[1]);
  }

  if (pose == 1) {
    plotPencilPoint(grid, tx, ty, 0, 1);
    plotPencilPoint(grid, tx, ty, -1, 0);
  } else if (pose != 2) {
    plotPencilPoint(grid, tx, ty, 0, 0);
  }
}

void buildWriteFrame(bool grid[kFaceRows][kFaceCols], int frame) {
  const int sweepY[] = {7, 9, 11};
  int cursor = 0;
  for (int line = 0; line < 3; ++line) {
    for (int step = 0; step < 8; ++step) {
      if (frame == cursor++) {
        const int tx = 12 + step;
        const bool press = step % 4 == 2;
        plotPencil(grid, tx, sweepY[line] + (press ? 1 : 0), press ? 1 : 0);
        return;
      }
    }
    if (line < 2) {
      if (frame == cursor++) {
        plotPencil(grid, 19, sweepY[line] - 1, 2);
        return;
      }
      if (frame == cursor++) {
        plotPencil(grid, 12, sweepY[line + 1] - 1, 2);
        return;
      }
    }
  }

  for (int hold = 0; hold < 8; ++hold) {
    if (frame == cursor++) {
      plotPencil(grid, 19, 11, 0);
      return;
    }
  }

  for (int lift = 1; lift < 5; ++lift) {
    if (frame == cursor++) {
      plotPencil(grid, 19 + lift, 11 - lift, 2);
      return;
    }
  }
}

void plotFaceLine(bool grid[kFaceRows][kFaceCols], int x0, int y0, int x1, int y1) {
  const int dx = abs(x1 - x0);
  const int sx = x0 < x1 ? 1 : -1;
  const int dy = -abs(y1 - y0);
  const int sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;

  while (true) {
    plotFacePixel(grid, x0, y0);
    if (x0 == x1 && y0 == y1) {
      break;
    }
    const int e2 = 2 * err;
    if (e2 >= dy) {
      err += dy;
      x0 += sx;
    }
    if (e2 <= dx) {
      err += dx;
      y0 += sy;
    }
  }
}

void plotEyeDash(bool grid[kFaceRows][kFaceCols], int x, int y) {
  plotFaceHLine(grid, y, x, x + 4);
}

void plotEyeCaret(bool grid[kFaceRows][kFaceCols], int x, int y) {
  plotFaceLine(grid, x, y + 2, x + 2, y);
  plotFaceLine(grid, x + 2, y, x + 4, y + 2);
}

void plotEyeRound(bool grid[kFaceRows][kFaceCols], int x, int y) {
  plotFaceHLine(grid, y, x + 1, x + 3);
  plotFaceHLine(grid, y + 4, x + 1, x + 3);
  plotFacePixel(grid, x, y + 1);
  plotFacePixel(grid, x, y + 2);
  plotFacePixel(grid, x, y + 3);
  plotFacePixel(grid, x + 4, y + 1);
  plotFacePixel(grid, x + 4, y + 2);
  plotFacePixel(grid, x + 4, y + 3);
}

void plotEyeX(bool grid[kFaceRows][kFaceCols], int x, int y) {
  plotFaceLine(grid, x, y, x + 4, y + 4);
  plotFaceLine(grid, x + 4, y, x, y + 4);
}

void plotEyeGreater(bool grid[kFaceRows][kFaceCols], int x, int y) {
  plotFaceLine(grid, x, y, x + 4, y + 3);
  plotFaceLine(grid, x, y + 6, x + 4, y + 3);
}

void plotEyeLess(bool grid[kFaceRows][kFaceCols], int x, int y) {
  plotFaceLine(grid, x + 4, y, x, y + 3);
  plotFaceLine(grid, x + 4, y + 6, x, y + 3);
}

void plotMouthUnderscore(bool grid[kFaceRows][kFaceCols]) {
  plotFaceHLine(grid, 10, 8, 11);
}

void plotMouthOpenSmall(bool grid[kFaceRows][kFaceCols], int frame) {
  if ((frame % 2) == 0) {
    plotFaceHLine(grid, 9, 8, 11);
    plotFaceHLine(grid, 11, 8, 11);
    plotFacePixel(grid, 8, 10);
    plotFacePixel(grid, 11, 10);
  } else {
    plotMouthUnderscore(grid);
  }
}

void plotWifiArc(bool grid[kFaceRows][kFaceCols], int level) {
  if (level == 1) {
    plotFaceHLine(grid, 8, 8, 12);
    plotFacePixel(grid, 7, 9);
    plotFacePixel(grid, 13, 9);
  } else if (level == 2) {
    plotFaceHLine(grid, 5, 6, 14);
    plotFacePixel(grid, 5, 6);
    plotFacePixel(grid, 15, 6);
    plotFacePixel(grid, 4, 7);
    plotFacePixel(grid, 16, 7);
  } else if (level == 3) {
    plotFaceHLine(grid, 2, 4, 16);
    plotFacePixel(grid, 3, 3);
    plotFacePixel(grid, 17, 3);
    plotFacePixel(grid, 2, 4);
    plotFacePixel(grid, 18, 4);
  }
}

void plotSendingWifi(bool grid[kFaceRows][kFaceCols], int frame) {
  const int pulse = frame % 6;
  const int activeArcs = pulse < 3 ? pulse + 1 : 5 - pulse;
  for (int level = 1; level <= activeArcs; ++level) {
    plotWifiArc(grid, level);
  }
}

void buildFaceGrid(bool grid[kFaceRows][kFaceCols], int frame) {
  clearFaceGrid(grid);

  if (faceStateIs("talk")) {
    plotEyeCaret(grid, 2, 4);
    plotEyeCaret(grid, 14, 4);
    plotMouthOpenSmall(grid, frame);
    return;
  }

  if (faceStateIs("rec")) {
    plotEyeRound(grid, 5, 3);
    plotEyeRound(grid, 11, 3);
    plotMouthUnderscore(grid);
    const int pulse = frame % 4;
    plotFaceLine(grid, 4, 4, 2, 2);
    plotFaceLine(grid, 4, 6, 1, 6);
    plotFaceLine(grid, 4, 8, 2, 10);
    plotFaceLine(grid, 16, 4, 18, 2);
    plotFaceLine(grid, 16, 6, 19, 6);
    plotFaceLine(grid, 16, 8, 18, 10);
    if (pulse >= 1) {
      plotFaceLine(grid, 2, 3, 0, 0);
      plotFaceLine(grid, 2, 6, 0, 6);
      plotFaceLine(grid, 2, 9, 0, 13);
      plotFaceLine(grid, 18, 3, 19, 0);
      plotFaceLine(grid, 18, 6, 19, 6);
      plotFaceLine(grid, 18, 9, 19, 13);
    }
    if (pulse >= 3) {
      plotFacePixel(grid, 0, 3);
      plotFacePixel(grid, 0, 10);
      plotFacePixel(grid, 19, 3);
      plotFacePixel(grid, 19, 10);
    }
    return;
  }

  if (faceStateIs("send")) {
    plotSendingWifi(grid, frame);
    return;
  }

  if (faceStateIs("transcribe")) {
    plotEyeRound(grid, 2, 3);
    plotEyeRound(grid, 14, 3);
    plotMouthOpenSmall(grid, frame);
    return;
  }

  if (faceStateIs("search") || faceStateIs("work")) {
    plotEyeRound(grid, 2, 3);
    plotEyeRound(grid, 14, 3);
    plotMouthUnderscore(grid);
    const int scanX = 6 + (frame % 8);
    plotFaceLine(grid, scanX, 2, scanX - 2, 7);
    return;
  }

  if (faceStateIs("write")) {
    plotEyeGreater(grid, 2, 3);
    plotEyeLess(grid, 14, 3);
    plotMouthUnderscore(grid);
    plotFaceLine(grid, 15 - (frame % 4), 10, 18 - (frame % 4), 7);
    return;
  }

  if (faceStateIs("cancel") || faceStateIs("error")) {
    plotEyeX(grid, 2, 3);
    plotEyeX(grid, 14, 3);
    plotMouthUnderscore(grid);
    return;
  }

  if ((frame % 12) < 10) {
    plotEyeRound(grid, 2, 3);
    plotEyeRound(grid, 14, 3);
  } else {
    plotEyeDash(grid, 2, 5);
    plotEyeDash(grid, 14, 5);
  }
  plotMouthUnderscore(grid);
}

void drawDotFace(bool force = false) {
  const int frameCount = faceFrameCount();
  if (shardFaceFrame >= frameCount) {
    shardFaceFrame = 0;
  }

  if (force || strcmp(renderedShardState, shardState) != 0) {
    strncpy(renderedShardState, shardState, sizeof(renderedShardState));
    renderedShardState[sizeof(renderedShardState) - 1] = '\0';
    shardFaceFrame = 0;
    hasRenderedFaceGrid = false;
  }

  bool grid[kFaceRows][kFaceCols];
  buildFaceGrid(grid, shardFaceFrame);

  tft.startWrite();
  for (int y = 0; y < kFaceRows; ++y) {
    for (int x = 0; x < kFaceCols; ++x) {
      if (!hasRenderedFaceGrid || renderedFaceGrid[y][x] != grid[y][x]) {
        tft.fillRect(kFaceX + x * kFaceCell, kFaceY + y * kFaceCell,
                     kFaceCell, kFaceCell, grid[y][x] ? shardColor() : backgroundColor());
        renderedFaceGrid[y][x] = grid[y][x];
      }
    }
  }
  tft.endWrite();
  hasRenderedFaceGrid = true;

  shardFaceFrame = (shardFaceFrame + 1) % frameCount;
  nextShardFaceAt = millis() + faceFrameInterval();
}

void buildConsoleText(char *dest, size_t destLen) {
  if (destLen == 0) {
    return;
  }

  const char *source = shardStatus[0] == '\0' ? ">READY" : shardStatus;
  size_t out = 0;
  if (source[0] != '>' && out + 1 < destLen) {
    dest[out++] = '>';
  }

  for (size_t i = 0; source[i] != '\0' && out + 1 < destLen; ++i) {
    const char c = source[i];
    if (c == '\r') {
      continue;
    }
    if (c == '\n' || c == '\t') {
      dest[out++] = ' ';
      continue;
    }
    if (static_cast<uint8_t>(c) >= 0x20) {
      dest[out++] = c;
    }
  }
  dest[out] = '\0';
}

void drawConsoleIfNeeded(bool force = false) {
  char text[kMaxMessageBytes + 2] = {};
  buildConsoleText(text, sizeof(text));

  tft.setFont(&fonts::efontJA_16);
  tft.setTextSize(1);
  tft.setTextWrap(false, false);
  const int32_t lineHeight = tft.fontHeight() + 2;
  const int32_t y = kConsoleTop + ((kConsoleBottom - kConsoleTop) - lineHeight) / 2;
  const int32_t lineX = roundBandX(y, lineHeight);
  const int32_t lineWidth = roundBandWidth(y, lineHeight);
  const int32_t textWidth = tft.textWidth(text);
  const bool scroll = textWidth > lineWidth;
  int32_t scrollOffset = 0;
  if (scroll) {
    const int32_t cycle = textWidth + lineWidth + 28;
    scrollOffset = static_cast<int32_t>((millis() / 65) % cycle);
  }

  if (!force && strcmp(renderedConsoleText, text) == 0 && renderedConsoleScroll == scrollOffset) {
    nextConsoleScrollAt = millis() + (scroll ? 65 : 500);
    return;
  }

  tft.fillRect(0, kConsoleTop, tft.width(), kConsoleBottom - kConsoleTop, backgroundColor());
  tft.setClipRect(lineX, kConsoleTop, lineWidth, kConsoleBottom - kConsoleTop);
  tft.setTextColor(terminalGreen(), backgroundColor());
  tft.setCursor(scroll ? lineX + lineWidth + 8 - scrollOffset : lineX, y);
  tft.print(text);
  if (scroll) {
    const int32_t repeatX = lineX + lineWidth + 8 - scrollOffset + textWidth + 28;
    if (repeatX < lineX + lineWidth) {
      tft.setCursor(repeatX, y);
      tft.print(text);
    }
  }
  tft.clearClipRect();

  strncpy(renderedConsoleText, text, sizeof(renderedConsoleText));
  renderedConsoleText[sizeof(renderedConsoleText) - 1] = '\0';
  renderedConsoleScroll = scrollOffset;
  nextConsoleScrollAt = millis() + (scroll ? 65 : 500);
}

void buildShardBody(char *body, size_t bodyLen) {
  if (bodyLen == 0) {
    return;
  }
  if (isWaitingTaskText(shardTask)) {
    body[0] = '\0';
    return;
  }

  const char *task = shardTask;
  if (shardDeadline[0] != '\0' && strchr(task, '\n') == nullptr) {
    snprintf(body, bodyLen, "%s  %s", task, shardDeadline);
  } else {
    snprintf(body, bodyLen, "%s", task);
  }
}

int taskLineCount() {
  if (isWaitingTaskText(shardTask)) {
    return 0;
  }
  int count = 1;
  for (const char *p = shardTask; *p != '\0'; ++p) {
    if (*p == '\n') {
      ++count;
    }
  }
  return count;
}

void getTaskLine(int index, char *dest, size_t destLen) {
  dest[0] = '\0';
  if (index < 0 || destLen == 0) {
    return;
  }

  const char *start = shardTask;
  for (int current = 0; current < index && *start != '\0'; ++current) {
    const char *next = strchr(start, '\n');
    if (next == nullptr) {
      return;
    }
    start = next + 1;
  }

  size_t out = 0;
  while (*start != '\0' && *start != '\n' && out + 1 < destLen) {
    dest[out++] = *start++;
  }
  dest[out] = '\0';
}

const char *taskDisplayText(char *line) {
  char *sep = strchr(line, kTaskIdSeparator);
  if (sep == nullptr) {
    return line;
  }
  return sep + 1;
}

void getTaskId(int index, char *dest, size_t destLen) {
  dest[0] = '\0';
  char line[kMaxMessageBytes + 1] = {};
  getTaskLine(index, line, sizeof(line));
  const char *sep = strchr(line, kTaskIdSeparator);
  if (sep == nullptr) {
    return;
  }

  const size_t len = i32Min(static_cast<int32_t>(sep - line), static_cast<int32_t>(destLen - 1));
  memcpy(dest, line, len);
  dest[len] = '\0';
}

void clampSelectedTask() {
  const int count = taskLineCount();
  if (count <= 0) {
    selectedTaskIndex = 0;
    return;
  }
  if (selectedTaskIndex < 0) {
    selectedTaskIndex = count - 1;
  }
  if (selectedTaskIndex >= count) {
    selectedTaskIndex = 0;
  }
}

void drawOneTaskLine(const char *text, int32_t y, bool selected) {
  const int32_t lineHeight = tft.fontHeight() + 2;
  int32_t lineX = roundBandX(y, lineHeight);
  int32_t lineWidth = roundBandWidth(y, lineHeight);

  if (selected) {
    const int32_t midY = y + lineHeight / 2;
    tft.fillTriangle(i32Max(2, lineX - 10), midY - 4,
                     i32Max(2, lineX - 10), midY + 4,
                     i32Max(8, lineX - 3), midY,
                     terminalGreen());
    lineX += 11;
    lineWidth -= 11;
  }

  const size_t length = strlen(text);
  size_t index = 0;
  int32_t cursorX = lineX;
  while (index < length) {
    char glyph[5] = {};
    const size_t glyphLength = utf8CharLength(text + index, length - index);
    memcpy(glyph, text + index, glyphLength);
    int32_t glyphWidth = tft.textWidth(glyph);
    if (glyphWidth <= 0) {
      glyphWidth = 8;
    }
    if (cursorX + glyphWidth > lineX + lineWidth) {
      break;
    }
    tft.setCursor(cursorX, y);
    tft.print(glyph);
    cursorX += glyphWidth;
    index += glyphLength;
  }
}

void applyTaskTextStyle() {
  tft.setFont(shardEnglishMode() ? &fonts::efontJA_16 : &fonts::efontJA_12);
  tft.setTextSize(1);
  tft.setTextWrap(false, false);
  tft.setTextColor(terminalGreen(), backgroundColor());
}

int32_t taskRowHeight() {
  return tft.fontHeight() + (shardEnglishMode() ? 4 : 5);
}

void drawTaskRow(int index, bool selected) {
  if (index < 0 || index >= taskLineCount()) {
    return;
  }
  applyTaskTextStyle();
  const int32_t lineHeight = taskRowHeight();
  const int32_t y = kTaskTop + index * lineHeight;
  if (y + lineHeight > kTaskBottom) {
    return;
  }

  tft.fillRect(0, y, tft.width(), lineHeight, backgroundColor());
  char line[kMaxMessageBytes + 1] = {};
  getTaskLine(index, line, sizeof(line));
  drawOneTaskLine(taskDisplayText(line), y, selected);
}

void drawTaskSelectionChange(int previousIndex, int currentIndex) {
  drawTaskRow(previousIndex, false);
  if (currentIndex != previousIndex) {
    drawTaskRow(currentIndex, true);
  }
  renderedSelectedTaskIndex = currentIndex;
}

void drawShardBodyIfNeeded(bool force = false) {
  char body[kMaxMessageBytes + 1] = {};
  buildShardBody(body, sizeof(body));

  clampSelectedTask();
  if (!force && renderedSelectedTaskIndex == selectedTaskIndex && strcmp(renderedShardBody, body) == 0) {
    return;
  }
  if (!force && taskLineCount() > 0 && renderedSelectedTaskIndex >= 0 && strcmp(renderedShardBody, body) == 0) {
    drawTaskSelectionChange(renderedSelectedTaskIndex, selectedTaskIndex);
    return;
  }

  tft.fillRect(0, kTaskTop, tft.width(), kTaskBottom - kTaskTop, backgroundColor());
  applyTaskTextStyle();

  const int count = taskLineCount();
  const int32_t lineHeight = taskRowHeight();
  int32_t y = kTaskTop;
  if (count <= 0) {
    drawRoundWrappedUtf8(body, kTaskTop, kTaskBottom);
  } else {
    for (int i = 0; i < count && y + lineHeight <= kTaskBottom; ++i) {
      char line[kMaxMessageBytes + 1] = {};
      getTaskLine(i, line, sizeof(line));
      drawOneTaskLine(taskDisplayText(line), y, i == selectedTaskIndex);
      y += lineHeight;
    }
  }

  strncpy(renderedShardBody, body, sizeof(renderedShardBody));
  renderedShardBody[sizeof(renderedShardBody) - 1] = '\0';
  renderedSelectedTaskIndex = selectedTaskIndex;
}

void drawShardScreen() {
  const bool firstDraw = !shardScreenActive;
  if (!shardScreenActive) {
    tft.fillScreen(backgroundColor());
    renderedShardBody[0] = '\0';
    renderedShardState[0] = '\0';
    renderedConsoleText[0] = '\0';
    renderedConsoleScroll = -1;
    hasRenderedFaceGrid = false;
    shardScreenActive = true;
  }

  drawDotFace(false);
  drawConsoleIfNeeded(firstDraw);
  drawShardBodyIfNeeded(firstDraw);
}

void readProtocolField(const char *&cursor, char *dest, size_t destLen) {
  size_t out = 0;
  while (*cursor != '\0' && *cursor != '|') {
    if (out + 1 < destLen) {
      dest[out++] = *cursor;
    }
    ++cursor;
  }
  dest[out] = '\0';
  if (*cursor == '|') {
    ++cursor;
  }
}

bool isTransientStatus(const char *status) {
  if (status == nullptr) {
    return false;
  }
  return strstr(status, "CLEARED TASK") != nullptr || strstr(status, "ADDED TASK") != nullptr;
}

void copyShardState(const char *state) {
  strncpy(shardState, state, sizeof(shardState));
  shardState[sizeof(shardState) - 1] = '\0';
}

void syncShardStateFromStatus() {
  if (strstr(shardStatus, "READY") != nullptr) {
    copyShardState("idle");
  } else if (strstr(shardStatus, "LISTENING") != nullptr) {
    copyShardState("rec");
  } else if (strstr(shardStatus, "SENDING") != nullptr) {
    copyShardState("send");
  } else if (strstr(shardStatus, "DETECTED") != nullptr || strstr(shardStatus, "TRANSCRIB") != nullptr) {
    copyShardState("transcribe");
  } else if (strstr(shardStatus, "SEARCH") != nullptr || strstr(shardStatus, "ANALYZ") != nullptr) {
    copyShardState("search");
  } else if (strstr(shardStatus, "ADDED TASK") != nullptr || strstr(shardStatus, "CLEARED TASK") != nullptr) {
    copyShardState("write");
  }
}

void scheduleTransientStatusReturn() {
  transientStatusReadyAt = isTransientStatus(shardStatus) ? millis() + kTransientStatusMs : 0;
}

void returnToReadyIfTransientExpired() {
  if (transientStatusReadyAt == 0 ||
      static_cast<long>(millis() - transientStatusReadyAt) < 0) {
    return;
  }

  transientStatusReadyAt = 0;
  copyShardState("idle");
  strncpy(shardStatus, ">READY", sizeof(shardStatus));
  shardStatus[sizeof(shardStatus) - 1] = '\0';
  saveShardSnapshot();
  if (!displaySleeping) {
    drawShardScreen();
  }
}

bool parseTpodShard(const char *message) {
  const size_t prefixLen = strlen(kTpodShardPrefix);
  if (strncmp(message, kTpodShardPrefix, prefixLen) != 0) {
    return false;
  }

  const char *cursor = message + prefixLen;
  char previousDeadline[sizeof(shardDeadline)] = {};
  char previousTask[sizeof(shardTask)] = {};
  strncpy(previousDeadline, shardDeadline, sizeof(previousDeadline));
  previousDeadline[sizeof(previousDeadline) - 1] = '\0';
  strncpy(previousTask, shardTask, sizeof(previousTask));
  previousTask[sizeof(previousTask) - 1] = '\0';

  readProtocolField(cursor, shardState, sizeof(shardState));
  applyLanguageFromState();
  readProtocolField(cursor, shardPriority, sizeof(shardPriority));
  readProtocolField(cursor, shardDeadline, sizeof(shardDeadline));
  readProtocolField(cursor, shardStatus, sizeof(shardStatus));
  readProtocolField(cursor, shardTask, sizeof(shardTask));
  if (shardEnglishMode()) {
    for (char *p = shardDeadline; *p != '\0'; ++p) {
      *p = static_cast<char>(toupper(static_cast<unsigned char>(*p)));
    }
    for (char *p = shardStatus; *p != '\0'; ++p) {
      *p = static_cast<char>(toupper(static_cast<unsigned char>(*p)));
    }
    for (char *p = shardTask; *p != '\0'; ++p) {
      *p = static_cast<char>(toupper(static_cast<unsigned char>(*p)));
    }
  }

  if (shardState[0] == '\0') {
    strncpy(shardState, "idle", sizeof(shardState));
    shardState[sizeof(shardState) - 1] = '\0';
  }
  if (shardStatus[0] == '\0') {
    strncpy(shardStatus, ">READY", sizeof(shardStatus));
    shardStatus[sizeof(shardStatus) - 1] = '\0';
  }
  syncShardStateFromStatus();
  if (shardTask[0] == '\0') {
    if (previousTask[0] != '\0') {
      strncpy(shardTask, previousTask, sizeof(shardTask));
    } else {
      strncpy(shardTask, defaultTaskText(), sizeof(shardTask));
    }
    shardTask[sizeof(shardTask) - 1] = '\0';
    strncpy(shardDeadline, previousDeadline, sizeof(shardDeadline));
    shardDeadline[sizeof(shardDeadline) - 1] = '\0';
  }
  scheduleTransientStatusReturn();
  return true;
}

void rememberSavedShard() {
  strncpy(savedShardTask, shardTask, sizeof(savedShardTask));
  savedShardTask[sizeof(savedShardTask) - 1] = '\0';
  strncpy(savedShardDeadline, shardDeadline, sizeof(savedShardDeadline));
  savedShardDeadline[sizeof(savedShardDeadline) - 1] = '\0';
  strncpy(savedShardState, shardState, sizeof(savedShardState));
  savedShardState[sizeof(savedShardState) - 1] = '\0';
  strncpy(savedShardLanguage, shardLanguage, sizeof(savedShardLanguage));
  savedShardLanguage[sizeof(savedShardLanguage) - 1] = '\0';
}

void setupNvs() {
  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    err = nvs_flash_init();
  }
  if (err != ESP_OK) {
    Serial.printf("NVS init failed: %s\n", esp_err_to_name(err));
  }
}

void saveShardSnapshot() {
  if (strcmp(savedShardTask, shardTask) == 0 &&
      strcmp(savedShardDeadline, shardDeadline) == 0 &&
      strcmp(savedShardState, shardState) == 0 &&
      strcmp(savedShardLanguage, shardLanguage) == 0) {
    return;
  }

  nvs_handle_t handle = 0;
  esp_err_t err = nvs_open(kPrefsNamespace, NVS_READWRITE, &handle);
  if (err != ESP_OK) {
    Serial.printf("NVS open failed for saving TPOD Shard: %s\n", esp_err_to_name(err));
    return;
  }

  err = nvs_set_str(handle, kPrefsStateKey, shardState);
  if (err == ESP_OK) {
    err = nvs_set_str(handle, kPrefsDeadlineKey, shardDeadline);
  }
  if (err == ESP_OK) {
    err = nvs_set_str(handle, kPrefsTaskKey, shardTask);
  }
  if (err == ESP_OK) {
    err = nvs_set_str(handle, kPrefsLanguageKey, shardLanguage);
  }
  if (err == ESP_OK) {
    err = nvs_commit(handle);
  }
  nvs_close(handle);
  if (err != ESP_OK) {
    Serial.printf("NVS save failed: %s\n", esp_err_to_name(err));
    return;
  }

  rememberSavedShard();
}

bool loadShardSnapshot() {
  nvs_handle_t handle = 0;
  esp_err_t err = nvs_open(kPrefsNamespace, NVS_READONLY, &handle);
  if (err != ESP_OK) {
    Serial.printf("NVS open failed for loading TPOD Shard: %s\n", esp_err_to_name(err));
    return false;
  }

  char task[kMaxMessageBytes + 1] = {};
  char deadline[sizeof(shardDeadline)] = {};
  char state[sizeof(shardState)] = "idle";
  char language[sizeof(shardLanguage)] = "ja";
  size_t len = sizeof(task);
  err = nvs_get_str(handle, kPrefsTaskKey, task, &len);
  if (err != ESP_OK) {
    nvs_close(handle);
    return false;
  }
  len = sizeof(deadline);
  if (nvs_get_str(handle, kPrefsDeadlineKey, deadline, &len) != ESP_OK) {
    deadline[0] = '\0';
  }
  len = sizeof(state);
  if (nvs_get_str(handle, kPrefsStateKey, state, &len) != ESP_OK) {
    strncpy(state, "idle", sizeof(state));
    state[sizeof(state) - 1] = '\0';
  }
  len = sizeof(language);
  if (nvs_get_str(handle, kPrefsLanguageKey, language, &len) != ESP_OK ||
      (strcmp(language, "en") != 0 && strcmp(language, "ja") != 0)) {
    strncpy(language, "ja", sizeof(language));
    language[sizeof(language) - 1] = '\0';
  }
  nvs_close(handle);

  if (task[0] == '\0') {
    return false;
  }

  strncpy(shardTask, task, sizeof(shardTask));
  shardTask[sizeof(shardTask) - 1] = '\0';
  strncpy(shardLanguage, language, sizeof(shardLanguage));
  shardLanguage[sizeof(shardLanguage) - 1] = '\0';
  strncpy(shardDeadline, deadline, sizeof(shardDeadline));
  shardDeadline[sizeof(shardDeadline) - 1] = '\0';
  strncpy(shardState, state, sizeof(shardState));
  shardState[sizeof(shardState) - 1] = '\0';
  if (shardState[0] == '\0') {
    copyShardState("idle");
  }
  strncpy(shardStatus, ">READY", sizeof(shardStatus));
  shardStatus[sizeof(shardStatus) - 1] = '\0';
  syncShardStateFromStatus();
  rememberSavedShard();
  return true;
}

void notifyClearTask(const char *taskId) {
  if (taskId == nullptr || taskId[0] == '\0' || txCharacteristic == nullptr || !bleClientConnected) {
    return;
  }
  char message[64] = {};
  snprintf(message, sizeof(message), "CLEAR|%s", taskId);
  txCharacteristic->setValue(reinterpret_cast<uint8_t *>(message), strlen(message));
  txCharacteristic->notify();
}

void removeSelectedTask() {
  const int count = taskLineCount();
  if (count <= 0) {
    return;
  }
  clampSelectedTask();

  char taskId[32] = {};
  getTaskId(selectedTaskIndex, taskId, sizeof(taskId));

  char rebuilt[kMaxMessageBytes + 1] = {};
  size_t out = 0;
  for (int i = 0; i < count; ++i) {
    if (i == selectedTaskIndex) {
      continue;
    }
    char line[kMaxMessageBytes + 1] = {};
    getTaskLine(i, line, sizeof(line));
    if (line[0] == '\0') {
      continue;
    }
    if (out > 0 && out + 1 < sizeof(rebuilt)) {
      rebuilt[out++] = '\n';
    }
    for (size_t j = 0; line[j] != '\0' && out + 1 < sizeof(rebuilt); ++j) {
      rebuilt[out++] = line[j];
    }
  }
  rebuilt[out] = '\0';

  if (rebuilt[0] == '\0') {
    strncpy(shardTask, defaultTaskText(), sizeof(shardTask));
  } else {
    strncpy(shardTask, rebuilt, sizeof(shardTask));
  }
  shardTask[sizeof(shardTask) - 1] = '\0';
  shardDeadline[0] = '\0';
  strncpy(shardState, "write", sizeof(shardState));
  shardState[sizeof(shardState) - 1] = '\0';
  strncpy(shardStatus, ">CLEARED TASK", sizeof(shardStatus));
  shardStatus[sizeof(shardStatus) - 1] = '\0';
  scheduleTransientStatusReturn();

  if (selectedTaskIndex >= taskLineCount()) {
    selectedTaskIndex = taskLineCount() - 1;
  }
  clampSelectedTask();
  saveShardSnapshot();
  drawShardScreen();
  drawShardBodyIfNeeded(true);
  notifyClearTask(taskId);
}

bool buttonPressed(int pin, bool &lastPressed, unsigned long &changedAt) {
  const bool pressed = digitalRead(pin) == LOW;
  const unsigned long now = millis();
  if (pressed != lastPressed && now - changedAt > 35) {
    changedAt = now;
    lastPressed = pressed;
    return pressed;
  }
  return false;
}

void pollButtons() {
  const bool prevPressed = buttonPressed(BUTTON_PREV_PIN, buttonPrevLast, buttonPrevChangedAt);
  const bool nextPressed = buttonPressed(BUTTON_NEXT_PIN, buttonNextLast, buttonNextChangedAt);
  const bool clearPressed = buttonPressed(BUTTON_CLEAR_PIN, buttonClearLast, buttonClearChangedAt);
  if (!prevPressed && !nextPressed && !clearPressed) {
    return;
  }

  const bool wasSleeping = displaySleeping;
  recordDisplayActivity(true);
  if (wasSleeping || !shardScreenActive || taskLineCount() <= 0) {
    return;
  }

  if (prevPressed) {
    --selectedTaskIndex;
    clampSelectedTask();
    drawShardBodyIfNeeded();
  }
  if (nextPressed) {
    ++selectedTaskIndex;
    clampSelectedTask();
    drawShardBodyIfNeeded();
  }
  if (clearPressed) {
    removeSelectedTask();
  }
}

void drawDisplay() {
  const int32_t x = safeX() + contentInset();
  const int32_t textX = x + kPromptWidth;
  const int32_t textWidth = safeWidth() - contentInset() * 2 - kPromptWidth;

  shardScreenActive = false;
  tft.fillScreen(backgroundColor());
  drawHeader("BLE terminal");
  drawPrompt();

  applyTerminalTextStyle();
  drawWrappedUtf8(displayText, textX, bodyTop(), textWidth, bodyHeight());
}

void redrawDisplayAfterWake(bool wasShardScreen) {
  if (wasShardScreen) {
    shardScreenActive = false;
    drawShardScreen();
  } else {
    drawDisplay();
  }
}

void wakeDisplay(bool redraw) {
  if (!displaySleeping) {
    return;
  }

  const bool wasShardScreen = shardScreenActive;
  displaySleeping = false;
  setDisplayPowerEnabled(true);
  nextShardFaceAt = millis();
  nextConsoleScrollAt = millis();

  if (redraw) {
    redrawDisplayAfterWake(wasShardScreen);
  } else if (wasShardScreen) {
    shardScreenActive = false;
  }
}

void recordDisplayActivity(bool redrawOnWake) {
  lastDisplayActivityAt = millis();
  wakeDisplay(redrawOnWake);
}

void sleepDisplayIfIdle() {
  if (displaySleeping || millis() - lastDisplayActivityAt < kDisplayIdleSleepMs) {
    return;
  }

  displaySleeping = true;
  tft.fillScreen(backgroundColor());
  setDisplayPowerEnabled(false);
}

void setDisplayText(const char *message) {
  recordDisplayActivity(false);
  if (parseTpodLanguage(message)) {
    saveShardSnapshot();
    drawShardScreen();
    return;
  }
  if (parseTpodShard(message)) {
    saveShardSnapshot();
    drawShardScreen();
    return;
  }

  strncpy(displayText, message, sizeof(displayText));
  displayText[kMaxMessageBytes] = '\0';
  if (displayText[0] == '\0') {
    strncpy(displayText, " ", sizeof(displayText));
    displayText[kMaxMessageBytes] = '\0';
  }
  drawDisplay();
}

void showStatus(const char *line1, const char *line2) {
  const int32_t x = safeX() + contentInset();
  const int32_t y = bodyTop();
  const int32_t width = safeWidth() - contentInset() * 2;

  shardScreenActive = false;
  tft.fillScreen(backgroundColor());
  drawHeader(kDeviceName);
  applyTerminalTextStyle();
  drawWrappedUtf8(line1, x, y, width, 24);
  tft.setFont(&fonts::efontJA_12);
  tft.setTextColor(dimGreen(), backgroundColor());
  tft.setCursor(x, y + 32);
  tft.print(line2);
}

void runDisplaySelfTest() {
  struct Screen {
    uint16_t color;
    const char *label;
  };

  const Screen screens[] = {
      {tft.color565(255, 0, 0), "LCD TEST RED"},
      {tft.color565(0, 255, 0), "LCD TEST GREEN"},
      {tft.color565(0, 0, 255), "LCD TEST BLUE"},
      {tft.color565(255, 255, 255), "LCD TEST WHITE"},
      {TFT_BLACK, "LCD TEST DONE"},
  };

  tft.setFont(&fonts::efontJA_16);
  tft.setTextSize(1);
  tft.setTextWrap(true, false);

  for (const auto &screen : screens) {
    Serial.println(screen.label);
    tft.fillScreen(screen.color);
    tft.setTextColor(screen.color == TFT_BLACK ? terminalGreen() : TFT_BLACK, screen.color);
    tft.setCursor(kMargin, kMargin);
    tft.print(screen.label);
    delay(700);
  }
}

class ServerCallbacks final : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer *server) override {
    bleClientConnected = true;
    Serial.println("BLE client connected");
  }

  void onDisconnect(NimBLEServer *server) override {
    bleClientConnected = false;
    Serial.println("BLE client disconnected");
    NimBLEDevice::startAdvertising();
  }
};

class RxCallbacks final : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *characteristic) override {
    const std::string value = characteristic->getValue();
    if (value.empty()) {
      queueMessage(reinterpret_cast<const uint8_t *>(" "), 1);
      return;
    }

    queueMessage(reinterpret_cast<const uint8_t *>(value.data()), value.length());
    Serial.print("Received UTF-8 bytes: ");
    Serial.println(value.c_str());
  }
};

void setupDisplay() {
  pinMode(TFT_BLK_PIN, OUTPUT);
  digitalWrite(TFT_BLK_PIN, TFT_BLK_ACTIVE ? HIGH : LOW);
  tft.init();
  tft.setRotation(TFT_ROTATION);
  tft.setBrightness(255);
#if RUN_LCD_SELF_TEST
  runDisplaySelfTest();
#endif
  showStatus(localizedText("起動中", "BOOTING"), localizedText("日本語フォント確認", "font check"));
  delay(1000);
}

void setupBle() {
  NimBLEDevice::init(kDeviceName);
  NimBLEDevice::setPower(ESP_PWR_LVL_P9);

  NimBLEServer *server = NimBLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks());

  NimBLEService *service = server->createService(kServiceUuid);
  NimBLECharacteristic *rxCharacteristic =
      service->createCharacteristic(kRxCharacteristicUuid,
                                    NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  rxCharacteristic->setCallbacks(new RxCallbacks());
  txCharacteristic =
      service->createCharacteristic(kTxCharacteristicUuid,
                                    NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
  txCharacteristic->setValue("");

  service->start();

  NimBLEAdvertising *advertising = NimBLEDevice::getAdvertising();
  advertising->setName(kDeviceName);
  advertising->addServiceUUID(kServiceUuid);
  advertising->start();
}

void setupButtons() {
  pinMode(BUTTON_PREV_PIN, INPUT_PULLUP);
  pinMode(BUTTON_NEXT_PIN, INPUT_PULLUP);
  pinMode(BUTTON_CLEAR_PIN, INPUT_PULLUP);
}

void logPm1Result(const char *action, m5pm1_err_t err) {
  if (err != M5PM1_OK) {
    Serial.printf("PM1 %s failed: %d\n", action, static_cast<int>(err));
  }
}

void setupPowerMonitor() {
  Wire.end();
  Wire.begin(48, 47, 100000U);
  const m5pm1_err_t err = pm1.begin(&Wire, M5PM1_DEFAULT_ADDR, 48, 47, M5PM1_I2C_FREQ_100K);
  if (err != M5PM1_OK) {
    pm1Ready = false;
    Serial.printf("PM1 init failed: %d\n", static_cast<int>(err));
    return;
  }

  pm1Ready = true;
  logPm1Result("timer clear", pm1.timerClear());
  logPm1Result("charge enable", pm1.setChargeEnable(true));
  logPm1Result("double-off disable", pm1.setDoubleOffDisable(true));
  logPm1Result("button irq clear", pm1.irqClearBtnAll());
  logPm1Result("system irq clear", pm1.irqClearSysAll());
  logPm1Result("gpio irq clear", pm1.irqClearGpioAll());
  Serial.println("PM1 power monitor ready, charge enabled, double-off disabled");
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(200);

  setupNvs();
  setupPowerMonitor();
  setupDisplay();
  setupButtons();
  hasStoredShard = loadShardSnapshot();
  setupBle();

  Serial.println("M5StampS3 BAT BLE TFT receiver ready");
  Serial.printf("TFT pins: RST GPIO%d, CS GPIO%d, DC GPIO%d, SDA/MOSI GPIO%d, SCL/SCK GPIO%d, BLK GPIO%d\n",
                TFT_RST_PIN, TFT_CS_PIN, TFT_DC_PIN, TFT_MOSI_PIN, TFT_SCLK_PIN, TFT_BLK_PIN);
  if (hasStoredShard) {
    drawShardScreen();
  } else {
    strncpy(shardState, "idle", sizeof(shardState));
    shardState[sizeof(shardState) - 1] = '\0';
    strncpy(shardStatus, ">READY", sizeof(shardStatus));
    shardStatus[sizeof(shardStatus) - 1] = '\0';
    strncpy(shardTask, defaultTaskText(), sizeof(shardTask));
    shardTask[sizeof(shardTask) - 1] = '\0';
    drawShardScreen();
  }
  lastDisplayActivityAt = millis();
}

void loop() {
  char local[kMaxMessageBytes + 1];
  bool shouldUpdate = false;

  portENTER_CRITICAL(&pendingMux);
  if (hasPendingText) {
    strncpy(local, pendingText, sizeof(local));
    local[kMaxMessageBytes] = '\0';
    hasPendingText = false;
    shouldUpdate = true;
  }
  portEXIT_CRITICAL(&pendingMux);

  if (shouldUpdate) {
    setDisplayText(local);
  }

  returnToReadyIfTransientExpired();
  pollButtons();
  sleepDisplayIfIdle();

  if (!displaySleeping && shardScreenActive && millis() >= nextShardFaceAt) {
    drawDotFace();
  }
  if (!displaySleeping && shardScreenActive && millis() >= nextConsoleScrollAt) {
    drawConsoleIfNeeded();
  }

  if (millis() - lastHeartbeatAt >= 2000) {
    lastHeartbeatAt = millis();
    Serial.println("Heartbeat: BLE LCD receiver running");
  }

  delay(10);
}
