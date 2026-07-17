#define LGFX_USE_V1

#include <Arduino.h>
#include <LovyanGFX.hpp>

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

#ifndef TFT_WIDTH
#define TFT_WIDTH 240
#endif

#ifndef TFT_HEIGHT
#define TFT_HEIGHT 240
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

#ifndef TFT_ROTATION
#define TFT_ROTATION 0
#endif

#ifndef TFT_SPI_WRITE_HZ
#define TFT_SPI_WRITE_HZ 500000
#endif

#ifndef TFT_SPI_DMA_CH
#define TFT_SPI_DMA_CH SPI_DMA_CH_AUTO
#endif

#ifndef TFT_DIAG_STATIC
#define TFT_DIAG_STATIC 0
#endif

#ifndef TFT_INVERT
#define TFT_INVERT 1
#endif

class LcdDiagDisplay : public lgfx::LGFX_Device {
  lgfx::Panel_GC9A01 panel_;
  lgfx::Bus_SPI bus_;

 public:
  LcdDiagDisplay() {
    auto busCfg = bus_.config();
    busCfg.spi_host = SPI2_HOST;
    busCfg.spi_mode = 0;
    busCfg.freq_write = TFT_SPI_WRITE_HZ;
    busCfg.freq_read = 8000000;
    busCfg.spi_3wire = false;
    busCfg.use_lock = true;
    busCfg.dma_channel = TFT_SPI_DMA_CH;
    busCfg.pin_sclk = TFT_SCLK_PIN;
    busCfg.pin_mosi = TFT_MOSI_PIN;
    busCfg.pin_miso = -1;
    busCfg.pin_dc = TFT_DC_PIN;
    bus_.config(busCfg);
    panel_.setBus(&bus_);

    auto panelCfg = panel_.config();
    panelCfg.pin_cs = TFT_CS_PIN;
    panelCfg.pin_rst = TFT_RST_PIN;
    panelCfg.pin_busy = -1;
    panelCfg.panel_width = TFT_WIDTH;
    panelCfg.panel_height = TFT_HEIGHT;
    panelCfg.memory_width = TFT_MEMORY_WIDTH;
    panelCfg.memory_height = TFT_MEMORY_HEIGHT;
    panelCfg.offset_x = TFT_OFFSET_X;
    panelCfg.offset_y = TFT_OFFSET_Y;
    panelCfg.offset_rotation = 0;
    panelCfg.dummy_read_pixel = 16;
    panelCfg.dummy_read_bits = 1;
    panelCfg.readable = false;
    panelCfg.invert = TFT_INVERT != 0;
    panelCfg.rgb_order = false;
    panelCfg.dlen_16bit = false;
    panelCfg.bus_shared = false;
    panel_.config(panelCfg);

    setPanel(&panel_);
  }
};

LcdDiagDisplay tft;

void drawLabel(const char *label, uint16_t fg, uint16_t bg) {
  tft.setTextDatum(textdatum_t::middle_center);
  tft.setTextColor(fg, bg);
  tft.setFont(&fonts::Font4);
  tft.drawString(label, TFT_WIDTH / 2, TFT_HEIGHT / 2);
}

void drawColorScreen(uint16_t color, const char *label) {
  Serial.println(label);
  tft.fillScreen(color);
#if !TFT_DIAG_STATIC
  drawLabel(label, color == TFT_BLACK ? TFT_GREEN : TFT_BLACK, color);
  delay(900);
#else
  delay(5000);
#endif
}

void drawGrid() {
  Serial.println("LCD DIAG GRID");
  tft.fillScreen(TFT_BLACK);
  for (int x = 0; x < TFT_WIDTH; x += 20) {
    tft.drawFastVLine(x, 0, TFT_HEIGHT, tft.color565(0, 80, 0));
  }
  for (int y = 0; y < TFT_HEIGHT; y += 20) {
    tft.drawFastHLine(0, y, TFT_WIDTH, tft.color565(0, 80, 0));
  }
  tft.drawCircle(TFT_WIDTH / 2, TFT_HEIGHT / 2, 100, TFT_GREEN);
  drawLabel("GRID", TFT_GREEN, TFT_BLACK);
  delay(1200);
}

void setup() {
  Serial.begin(115200);
  delay(1200);

  pinMode(TFT_BLK_PIN, OUTPUT);
  digitalWrite(TFT_BLK_PIN, TFT_BLK_ACTIVE ? HIGH : LOW);

  Serial.println();
  Serial.println("TPOD_LCD_DIAG_SLOW");
  Serial.printf("pins: RST=G%d CS=G%d DC=G%d MOSI=G%d SCLK=G%d BLK=G%d hz=%d dma=%d static=%d\n",
                TFT_RST_PIN,
                TFT_CS_PIN,
                TFT_DC_PIN,
                TFT_MOSI_PIN,
                TFT_SCLK_PIN,
                TFT_BLK_PIN,
                TFT_SPI_WRITE_HZ,
                TFT_SPI_DMA_CH,
                TFT_DIAG_STATIC);

  tft.init();
  tft.setRotation(TFT_ROTATION);
  tft.setBrightness(255);
}

void loop() {
  drawColorScreen(TFT_RED, "RED");
  drawColorScreen(TFT_GREEN, "GREEN");
  drawColorScreen(TFT_BLUE, "BLUE");
  drawColorScreen(TFT_WHITE, "WHITE");
  drawGrid();
}
