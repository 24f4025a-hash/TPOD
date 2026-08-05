#define LGFX_USE_V1

#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <Wire.h>
#include <M5PM1.h>
#include <NimBLEDevice.h>
#include <SPIFFS.h>
#include <ctype.h>
#include <cstring>
#include <driver/i2s.h>
#include <esp_err.h>
#include <esp_heap_caps.h>
#include <esp_sleep.h>
#include <esp_system.h>
#include <math.h>
#include <nvs.h>
#include <nvs_flash.h>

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

#ifndef TFT_BACKLIGHT_ACTIVE_DUTY
#define TFT_BACKLIGHT_ACTIVE_DUTY 255
#endif

#ifndef TFT_BACKLIGHT_IDLE_DUTY
#define TFT_BACKLIGHT_IDLE_DUTY 0
#endif

#ifndef TFT_BACKLIGHT_CONNECTED_IDLE_DUTY
#define TFT_BACKLIGHT_CONNECTED_IDLE_DUTY 18
#endif

#ifndef TPOD_DISPLAY_INIT_DELAY_MS
#define TPOD_DISPLAY_INIT_DELAY_MS 120UL
#endif

#ifndef TPOD_DISPLAY_STARTUP_RECOVERY_DELAY_MS
#define TPOD_DISPLAY_STARTUP_RECOVERY_DELAY_MS 0UL
#endif

#ifndef TPOD_DISPLAY_RECOVERY_DELAY_MS
#define TPOD_DISPLAY_RECOVERY_DELAY_MS 700UL
#endif

#ifndef TPOD_DISPLAY_RESET_LOW_MS
#define TPOD_DISPLAY_RESET_LOW_MS 150UL
#endif

#ifndef TPOD_DISPLAY_RESET_HIGH_MS
#define TPOD_DISPLAY_RESET_HIGH_MS 300UL
#endif

#ifndef TPOD_DISPLAY_HEALTH_REINIT_MS
#define TPOD_DISPLAY_HEALTH_REINIT_MS 0UL
#endif

#ifndef TPOD_DISPLAY_DIM_AFTER_MS
#define TPOD_DISPLAY_DIM_AFTER_MS 30000UL
#endif

#ifndef TPOD_DISPLAY_SLEEP_AFTER_MS
#define TPOD_DISPLAY_SLEEP_AFTER_MS 35000UL
#endif

#ifndef TPOD_DISPLAY_WAKE_GUARD_MS
#define TPOD_DISPLAY_WAKE_GUARD_MS 5000UL
#endif

#ifndef TPOD_DEEP_SLEEP_AFTER_MS
#define TPOD_DEEP_SLEEP_AFTER_MS (2UL * 60UL * 60UL * 1000UL)
#endif

#ifndef TPOD_BATTERY_SAMPLE_INTERVAL_MS
#define TPOD_BATTERY_SAMPLE_INTERVAL_MS 60000UL
#endif

#ifndef TPOD_BATTERY_CHARGING_SAMPLE_INTERVAL_MS
#define TPOD_BATTERY_CHARGING_SAMPLE_INTERVAL_MS 30000UL
#endif

#ifndef TPOD_BATTERY_TELEMETRY_INTERVAL_MS
#define TPOD_BATTERY_TELEMETRY_INTERVAL_MS 120000UL
#endif

#ifndef TPOD_BATTERY_CHARGING_TELEMETRY_INTERVAL_MS
#define TPOD_BATTERY_CHARGING_TELEMETRY_INTERVAL_MS 30000UL
#endif

#ifndef TPOD_BATTERY_CHARGE_ENABLE
#define TPOD_BATTERY_CHARGE_ENABLE 1
#endif

#ifndef TPOD_CHARGE_ENABLE_DELAY_MS
#define TPOD_CHARGE_ENABLE_DELAY_MS 7000UL
#endif

#ifndef TPOD_CHARGE_LIMIT_LOW_CURRENT
#define TPOD_CHARGE_LIMIT_LOW_CURRENT 1
#endif

#ifndef TPOD_BATTERY_SYNC_STALE_MS
#define TPOD_BATTERY_SYNC_STALE_MS (10UL * 60UL * 1000UL)
#endif

#ifndef TPOD_EXTERNAL_POWER_SLEEP_HOLD_MS
#define TPOD_EXTERNAL_POWER_SLEEP_HOLD_MS (10UL * 60UL * 1000UL)
#endif

#ifndef TPOD_BLE_IDLE_TX_POWER
#define TPOD_BLE_IDLE_TX_POWER ESP_PWR_LVL_P9
#endif

#ifndef TPOD_BLE_ACTIVE_TX_POWER
#define TPOD_BLE_ACTIVE_TX_POWER ESP_PWR_LVL_P9
#endif

#ifndef TPOD_BLE_ADV_FAST_MIN_INTERVAL
#define TPOD_BLE_ADV_FAST_MIN_INTERVAL 160
#endif

#ifndef TPOD_BLE_ADV_FAST_MAX_INTERVAL
#define TPOD_BLE_ADV_FAST_MAX_INTERVAL 240
#endif

#ifndef TPOD_BLE_ADV_SLOW_MIN_INTERVAL
#define TPOD_BLE_ADV_SLOW_MIN_INTERVAL 160
#endif

#ifndef TPOD_BLE_ADV_SLOW_MAX_INTERVAL
#define TPOD_BLE_ADV_SLOW_MAX_INTERVAL 240
#endif

#ifndef TPOD_BLE_CONN_IDLE_MIN_INTERVAL
#define TPOD_BLE_CONN_IDLE_MIN_INTERVAL 6
#endif

#ifndef TPOD_BLE_CONN_IDLE_MAX_INTERVAL
#define TPOD_BLE_CONN_IDLE_MAX_INTERVAL 6
#endif

#ifndef TPOD_BLE_CONN_IDLE_LATENCY
#define TPOD_BLE_CONN_IDLE_LATENCY 0
#endif

#ifndef TPOD_BLE_CONN_IDLE_TIMEOUT
#define TPOD_BLE_CONN_IDLE_TIMEOUT 200
#endif

#ifndef TPOD_BLE_CONN_ACTIVE_MIN_INTERVAL
#define TPOD_BLE_CONN_ACTIVE_MIN_INTERVAL 6
#endif

#ifndef TPOD_BLE_CONN_ACTIVE_MAX_INTERVAL
#define TPOD_BLE_CONN_ACTIVE_MAX_INTERVAL 6
#endif

#ifndef TPOD_BLE_CONN_ACTIVE_LATENCY
#define TPOD_BLE_CONN_ACTIVE_LATENCY 0
#endif

#ifndef TPOD_BLE_CONN_ACTIVE_TIMEOUT
#define TPOD_BLE_CONN_ACTIVE_TIMEOUT 200
#endif

#ifndef TPOD_CAPTURE_IDLE_DELAY_MS
#define TPOD_CAPTURE_IDLE_DELAY_MS 50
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

#ifndef PDM_CLK_PIN
#define PDM_CLK_PIN 10
#endif

#ifndef PDM_DATA_PIN
#define PDM_DATA_PIN 11
#endif

#ifndef PDM_SAMPLE_RATE
#define PDM_SAMPLE_RATE 16000
#endif

#ifndef TFT_WIDTH
#define TFT_WIDTH 240
#endif

#ifndef TFT_HEIGHT
#define TFT_HEIGHT 240
#endif

#ifndef TFT_ROTATION
#define TFT_ROTATION 0
#endif

#ifndef TFT_SPI_WRITE_HZ
#define TFT_SPI_WRITE_HZ 2000000
#endif

#ifndef TFT_INVERT
#define TFT_INVERT 1
#endif

#ifndef TPOD_TASK_ADD_ANIM
#define TPOD_TASK_ADD_ANIM 0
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
  lgfx::Panel_GC9A01 panel_;
  lgfx::Bus_SPI bus_;

 public:
  LGFX_StampS3BatTft() {
    auto busCfg = bus_.config();
    busCfg.spi_host = SPI2_HOST;
    busCfg.spi_mode = 0;
    busCfg.freq_write = TFT_SPI_WRITE_HZ;
    busCfg.freq_read = 16000000;
    busCfg.spi_3wire = false;
    busCfg.use_lock = true;
    busCfg.dma_channel = SPI_DMA_CH_AUTO;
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

namespace {
constexpr char kDeviceName[] = "M5STAMPS3BAT-ADPCM";
constexpr char kServiceUuid[] = "6e400001-b5a3-f393-e0a9-e50e24dcca9e";
constexpr char kRxCharacteristicUuid[] = "6e400002-b5a3-f393-e0a9-e50e24dcca9e";
constexpr char kTxCharacteristicUuid[] = "6e400003-b5a3-f393-e0a9-e50e24dcca9e";
constexpr char kTpodShardPrefix[] = "TPODSHARD|";
constexpr char kTpodPopupPrefix[] = "TPODPOP|";
constexpr char kTpodLanguagePrefix[] = "TPODLANG|";
constexpr char kPrefsNamespace[] = "tpodshard";
constexpr char kPrefsTaskKey[] = "task";
constexpr char kPrefsDeadlineKey[] = "deadline";
constexpr char kPrefsPriorityKey[] = "priority";
constexpr char kPrefsLanguageKey[] = "lang";
constexpr char kPendingRecordingPath[] = "/tpod_pending.adp";
constexpr char kPendingRecordingTempPath[] = "/tpod_pending.tmp";
constexpr uint32_t kPendingRecordingMagic = 0x54504F44;  // "TPOD"
constexpr uint16_t kPendingRecordingVersion = 1;
constexpr i2s_port_t kI2sPort = I2S_NUM_0;
constexpr size_t kBleMtuBytes = 517;
constexpr size_t kMinBleMtuBytes = 247;
constexpr size_t kPacketHeaderBytes = 16;
// Pixel's GATT stack discards characteristic values above 512 bytes even when
// the negotiated ATT payload is 514 bytes (MTU 517).
constexpr size_t kAndroidGattMaxAttributeBytes = 512;
constexpr size_t kPdmReadSamples = 456;
constexpr size_t kMinSamplesPerPacket = (kMinBleMtuBytes - 3 - kPacketHeaderBytes) * 2;
constexpr size_t kMaxBlePacketBytes =
    (kBleMtuBytes - 3) < kAndroidGattMaxAttributeBytes ?
        (kBleMtuBytes - 3) : kAndroidGattMaxAttributeBytes;
constexpr size_t kMaxSamplesPerPacket = (kMaxBlePacketBytes - kPacketHeaderBytes) * 2;
constexpr size_t kPacketBytes = kPacketHeaderBytes + (kMaxSamplesPerPacket / 2);
constexpr size_t kBleAttPayloadBytes = kBleMtuBytes - 3;
static_assert(kPacketBytes <= kBleAttPayloadBytes, "ADPCM packet must fit in one BLE ATT payload");
constexpr uint16_t kMaxRecordSeconds = 12;
constexpr size_t kMaxPcmSamples = static_cast<size_t>(PDM_SAMPLE_RATE) * kMaxRecordSeconds;
constexpr size_t kMaxDataPackets =
    (kMaxPcmSamples + kMinSamplesPerPacket - 1) / kMinSamplesPerPacket;
constexpr size_t kPacketStoreBytes = kMaxDataPackets * kPacketBytes;
constexpr size_t kPcmStoreBytes = kMaxPcmSamples * sizeof(int16_t);
constexpr unsigned long kLongPressMs = 0;
constexpr unsigned long kButtonDebounceMs = 35;
constexpr unsigned long kVoicePressMinMs = 420;
constexpr unsigned long kClearCancelHoldMs = 650;
constexpr unsigned long kConsoleTypeIntervalMs = 20;
constexpr unsigned long kConsoleDotIntervalMs = 280;
constexpr unsigned long kTaskTypeIntervalMs = 50;
constexpr unsigned long kTaskPromptClearMs = 160;
constexpr unsigned long kIndicationTimeoutMs = 1200;
constexpr unsigned long kIndicationGapMs = 0;
constexpr unsigned long kSendingAnimationMinMs = 450;
constexpr unsigned long kSerialDebugSendTestMs = 5000;
constexpr unsigned long kSerialDebugSendTestMaxMs = 15000;
constexpr unsigned long kRecordingUiIntervalMs = 250;
constexpr unsigned long kBatterySampleIntervalMs = TPOD_BATTERY_SAMPLE_INTERVAL_MS;
constexpr unsigned long kBatteryChargingSampleIntervalMs = TPOD_BATTERY_CHARGING_SAMPLE_INTERVAL_MS;
constexpr unsigned long kBatteryTelemetryIntervalMs = TPOD_BATTERY_TELEMETRY_INTERVAL_MS;
constexpr unsigned long kBatteryChargingTelemetryIntervalMs = TPOD_BATTERY_CHARGING_TELEMETRY_INTERVAL_MS;
constexpr bool kBatteryChargeEnable = TPOD_BATTERY_CHARGE_ENABLE != 0;
constexpr unsigned long kChargeEnableDelayMs = TPOD_CHARGE_ENABLE_DELAY_MS;
constexpr bool kChargeLimitLowCurrent = TPOD_CHARGE_LIMIT_LOW_CURRENT != 0;
constexpr unsigned long kBatterySyncStaleMs = TPOD_BATTERY_SYNC_STALE_MS;
constexpr unsigned long kExternalPowerSleepHoldMs = TPOD_EXTERNAL_POWER_SLEEP_HOLD_MS;
constexpr unsigned long kBleHeartbeatTimeoutMs = 35000;
constexpr unsigned long kPairingHoldMs = 1200;
constexpr unsigned long kPairingModeMs = 60000;
constexpr unsigned long kDisplayDimAfterMs = TPOD_DISPLAY_DIM_AFTER_MS;
constexpr unsigned long kDisplaySleepAfterMs = TPOD_DISPLAY_SLEEP_AFTER_MS;
constexpr unsigned long kDisplayWakeGuardMs = TPOD_DISPLAY_WAKE_GUARD_MS;
constexpr unsigned long kDeepSleepAfterMs = TPOD_DEEP_SLEEP_AFTER_MS;
constexpr unsigned long kDisplayInitDelayMs = TPOD_DISPLAY_INIT_DELAY_MS;
constexpr unsigned long kDisplayStartupRecoveryDelayMs =
    TPOD_DISPLAY_STARTUP_RECOVERY_DELAY_MS;
constexpr unsigned long kDisplayRecoveryDelayMs = TPOD_DISPLAY_RECOVERY_DELAY_MS;
constexpr unsigned long kDisplayResetLowMs = TPOD_DISPLAY_RESET_LOW_MS;
constexpr unsigned long kDisplayResetHighMs = TPOD_DISPLAY_RESET_HIGH_MS;
constexpr unsigned long kDisplayHealthReinitMs = TPOD_DISPLAY_HEALTH_REINIT_MS;
constexpr uint8_t kConnectedIdleBacklightDuty = TFT_BACKLIGHT_CONNECTED_IDLE_DUTY;
constexpr TickType_t kCaptureIdleDelayTicks = pdMS_TO_TICKS(TPOD_CAPTURE_IDLE_DELAY_MS);
constexpr uint16_t kBleAdvFastMinInterval = TPOD_BLE_ADV_FAST_MIN_INTERVAL;
constexpr uint16_t kBleAdvFastMaxInterval = TPOD_BLE_ADV_FAST_MAX_INTERVAL;
constexpr uint16_t kBleAdvSlowMinInterval = TPOD_BLE_ADV_SLOW_MIN_INTERVAL;
constexpr uint16_t kBleAdvSlowMaxInterval = TPOD_BLE_ADV_SLOW_MAX_INTERVAL;
constexpr uint16_t kBleConnIdleMinInterval = TPOD_BLE_CONN_IDLE_MIN_INTERVAL;
constexpr uint16_t kBleConnIdleMaxInterval = TPOD_BLE_CONN_IDLE_MAX_INTERVAL;
constexpr uint16_t kBleConnIdleLatency = TPOD_BLE_CONN_IDLE_LATENCY;
constexpr uint16_t kBleConnIdleTimeout = TPOD_BLE_CONN_IDLE_TIMEOUT;
constexpr uint16_t kBleConnActiveMinInterval = TPOD_BLE_CONN_ACTIVE_MIN_INTERVAL;
constexpr uint16_t kBleConnActiveMaxInterval = TPOD_BLE_CONN_ACTIVE_MAX_INTERVAL;
constexpr uint16_t kBleConnActiveLatency = TPOD_BLE_CONN_ACTIVE_LATENCY;
constexpr uint16_t kBleConnActiveTimeout = TPOD_BLE_CONN_ACTIVE_TIMEOUT;
constexpr uint8_t kBacklightPwmChannel = 0;
constexpr uint32_t kBacklightPwmHz = 20000;
constexpr uint8_t kBacklightPwmBits = 8;
constexpr uint8_t kPacketVersion = 1;
constexpr uint8_t kPacketTypeStart = 1;
constexpr uint8_t kPacketTypeData = 2;
constexpr uint8_t kPacketTypeEnd = 3;
constexpr size_t kMaxShardMessageBytes = 440;
constexpr size_t kMaxPopupBytes = 220;
constexpr uint8_t kPendingShardQueueDepth = 6;
constexpr int32_t kFaceCols = 20;
constexpr int32_t kFaceRows = 14;
constexpr int32_t kFaceCell = 3;
constexpr int32_t kFaceX = (TFT_WIDTH - kFaceCols * kFaceCell) / 2;
constexpr int32_t kFaceY = 2;
constexpr int32_t kTaskLineHeight = 16;
constexpr int32_t kTaskMaxVisible = 8;
constexpr int32_t kConsoleSpriteHeight = 30;
constexpr int32_t kTaskSpriteJaHeight = 16;
constexpr int32_t kTaskSpriteEnHeight = 20;
constexpr int32_t kConsoleTopY = 38;
constexpr int32_t kStatusTextY = 39;
constexpr int32_t kMainDividerY = 64;
constexpr int32_t kTaskAreaTopY = 73;
constexpr int32_t kPopupProgressY = kMainDividerY + 2;
constexpr int32_t kPopupTextY = kMainDividerY + 10;
constexpr int32_t kPopupDividerY = kMainDividerY + 38;
constexpr int32_t kPopupTaskAreaTopY = kPopupDividerY + 8;
constexpr float kPreEmphasisAlpha = 0.95f;
constexpr float kAdpcmTargetRms = 0.25f * 32767.0f;
constexpr float kAdpcmMaxGain = 40.0f;
constexpr int16_t kNoiseGateCounts = 10;

const int kIndexTable[16] = {
    -1, -1, -1, -1, 2, 4, 6, 8,
    -1, -1, -1, -1, 2, 4, 6, 8,
};

const int kStepTable[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17,
    19, 21, 23, 25, 28, 31, 34, 37, 41, 45,
    50, 55, 60, 66, 73, 80, 88, 97, 107, 118,
    130, 143, 157, 173, 190, 209, 230, 253, 279, 307,
    337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
    876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066,
    2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358,
    5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899,
    15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767,
};

struct AdpcmState {
  int predictor = 0;
  int index = 0;
};

struct BatteryStatus {
  bool valid = false;
  bool externalPower = false;
  uint16_t vbatMv = 0;
  uint16_t vinMv = 0;
  uint16_t fiveVoltMv = 0;
  String source = "unknown";
  String mode = "unknown";
};

struct __attribute__((packed)) PendingRecordingHeader {
  uint32_t magic = kPendingRecordingMagic;
  uint16_t version = kPendingRecordingVersion;
  uint16_t headerBytes = 0;
  uint16_t recordingId = 0;
  uint16_t encodedBlockSamples = 0;
  uint32_t recordedSamples = 0;
  uint32_t recordedDurationMs = 0;
  uint32_t payloadBytes = 0;
  uint32_t checksum = 0;
};

LGFX_StampS3BatTft tft;
LGFX_Sprite consoleSprite(&tft);
LGFX_Sprite taskSpriteJa(&tft);
LGFX_Sprite taskSpriteEn(&tft);
LGFX_Sprite lowerSprite(&tft);
M5PM1 pm1;
NimBLECharacteristic *txCharacteristic = nullptr;
NimBLEServer *bleServer = nullptr;
bool bleClientConnected = false;
bool bleAdvertisingConfigured = false;
uint16_t activeConnHandle = 0;
volatile unsigned long lastBleActivityAt = 0;
uint16_t peerMtu = kMinBleMtuBytes;
uint16_t encodedBlockSamples = kMinSamplesPerPacket;

uint8_t *packetStore = nullptr;
int16_t *pcmStore = nullptr;
size_t dataPacketCount = 0;
volatile uint32_t recordedSamples = 0;
uint16_t recordingId = 0;
volatile bool recording = false;
volatile bool captureBusy = false;
volatile bool recordingFull = false;
bool sending = false;
bool pendingRecording = false;
bool pendingRecordingPersisted = false;
bool pendingRecordingStorageReady = false;
volatile bool pendingRecordingSendRequested = false;
unsigned long pressStartedAt = 0;
unsigned long recordingStartedAt = 0;
unsigned long lastStatusAt = 0;
unsigned long lastRecordingUiAt = 0;
unsigned long lastBatterySampleAt = 0;
unsigned long lastBatteryTelemetryAt = 0;
BatteryStatus batteryStatus;
int syncedBatteryPercent = -1;
unsigned long lastBatterySyncAt = 0;
bool chargeEnablePending = false;
bool chargeEnabledApplied = false;
unsigned long chargeEnableAt = 0;
unsigned long lastExternalPowerSeenAt = 0;
unsigned long lastExternalPowerChangedAt = 0;
bool batteryIndicatorRedrawRequested = false;
bool batteryIndicatorVisible = false;
float preEmphasisPrev = 0.0f;
AdpcmState adpcmState;
volatile bool indicationDone = false;
volatile bool indicationFailed = false;
TaskHandle_t captureTaskHandle = nullptr;
bool shardScreenActive = false;
volatile bool shardRedrawRequested = false;
volatile bool shardConsoleRedrawRequested = false;
volatile bool shardFaceRedrawRequested = false;
volatile bool shardTaskRedrawRequested = false;
bool clearModeActive = false;
bool clearModeReleaseRequired = false;
bool popupActive = false;
String shardState = "idle";
String shardLanguage = "ja";
String shardPriority = "";
String shardDeadline = "";
String shardStatus = ">READY";
String shardTask = "タスク待機中";
String popupText = "";
int selectedTaskIndex = 0;
int renderedSelectedTaskIndex = -1;
char pendingShardMessages[kPendingShardQueueDepth][kMaxShardMessageBytes + 1] = {};
volatile uint8_t pendingShardHead = 0;
volatile uint8_t pendingShardTail = 0;
volatile uint8_t pendingShardCount = 0;
portMUX_TYPE pendingShardMux = portMUX_INITIALIZER_UNLOCKED;
uint8_t shardFaceFrame = 0;
unsigned long nextShardFaceAt = 0;
unsigned long popupStartedAt = 0;
unsigned long popupDurationMs = 5000;
unsigned long nextPopupProgressAt = 0;
int popupRenderedProgress = -1;
String renderedFaceState = "";
String renderedShardStatus = "";
String consoleAnimBase = "";
String consoleRenderedText = "";
size_t consoleRevealBytes = 0;
bool consoleTypeActive = false;
bool consoleDotLoopActive = false;
uint8_t consoleDotCount = 0;
unsigned long nextConsoleAnimAt = 0;
bool taskAddAnimActive = false;
bool taskAddAwaitPromptClear = false;
int taskAddAnimIndex = -1;
String taskAddAnimText = "";
String taskAddRenderedText = "";
size_t taskAddRevealBytes = 0;
unsigned long nextTaskAddAnimAt = 0;
bool renderedFaceGrid[kFaceRows][kFaceCols] = {};
bool hasRenderedFaceGrid = false;
bool button1Last = false;
bool button2Last = false;
bool button3Last = false;
unsigned long button1ChangedAt = 0;
unsigned long button2ChangedAt = 0;
unsigned long button3ChangedAt = 0;
unsigned long button1PressedAt = 0;
bool button1VoiceStarted = false;
volatile bool pairingModeActive = false;
unsigned long pairingModeUntil = 0;
unsigned long pairingChordStartedAt = 0;
bool pairingChordReleaseRequired = false;
volatile bool pairingConnectedNoticeRequested = false;
bool pairingConnectedNoticeActive = false;
unsigned long pairingConnectedNoticeUntil = 0;
String pairingQrPayload = "";
bool pm1Ready = false;
volatile bool displayWakeRequested = false;
bool displaySleeping = false;
bool displayDimmed = false;
bool displayOutputBlanked = false;
bool displaySleptWithExternalPower = false;
bool displaySleptWithUsb = false;
unsigned long lastDisplayActivityAt = 0;
unsigned long displayWakeGuardUntil = 0;
bool displayStartupRecoveryPending = false;
unsigned long displayStartupRecoveryAt = 0;
bool displayRecoveryPending = false;
unsigned long displayRecoveryAt = 0;
bool displaySoftRedrawPending = false;
unsigned long displaySoftRedrawAt = 0;
unsigned long nextDisplayHealthReinitAt = 0;
volatile bool systemRestartRequested = false;
bool usbConsoleStateKnown = false;
bool lastUsbConsoleConnected = false;
bool wakeButtonReleaseRequired = false;
bool pdmClockRunning = false;
bool backlightPwmAttached = false;
bool backlightDutyApplied = false;
uint8_t appliedBacklightDuty = 0;

uint16_t terminalGreen() {
  return tft.color565(60, 255, 110);
}

uint16_t dimGreen() {
  return tft.color565(26, 150, 65);
}

uint16_t terminalAmber() {
  return tft.color565(255, 181, 61);
}

template <typename Canvas>
void resetTextState(Canvas &canvas) {
  canvas.setTextDatum(textdatum_t::top_left);
  canvas.setTextWrap(false, false);
  canvas.setTextSize(1);
  canvas.setTextColor(terminalGreen(), TFT_BLACK);
}

void requestDisplayWake() {
  displayWakeRequested = true;
}

bool powerButtonHeld();
bool anyButtonHeld();
bool refreshBatteryStatusIfNeeded(bool force = false);
int displayBatteryPercent();
bool handleBatterySyncCommand(const std::string &value);
bool handleBleControlCommand(const std::string &value);
void applyChargePolicy(bool force = false);
void updateChargePolicy();
bool statusUsesDotLoop(const String &status);
bool statusShouldWakeDisplay(const String &status);
bool usbConsoleConnected();
bool externalPowerRecentlySeen();
void blankDisplayForSleep();
void restoreDisplayFromSleep();
void setupTextSprites();
void drawShardIfRequested();
void startConsoleAnimation(bool force);
void saveShardSnapshot();
void requestDisplayRecovery(unsigned long delayMs);
void updateDisplayRecovery();
void requestDisplaySoftRedraw(unsigned long delayMs);
void updateDisplaySoftRedraw();

bool displayHoldActive() {
  return recording || sending || pairingModeActive || pairingConnectedNoticeActive ||
         popupActive;
}

bool displayCanDraw() {
  return !displaySleeping && !displayDimmed;
}

bool displayShouldStaySoftAwake() {
  return false;
}

bool displayShouldStayFullyAwake() {
  return false;
}

bool statusShouldWakeDisplay(const String &status) {
  String upper = status;
  upper.toUpperCase();
  if (upper.indexOf("READY") >= 0 ||
      upper.indexOf("PING") >= 0 ||
      upper.indexOf("PONG") >= 0 ||
      upper.indexOf("BAT") >= 0 ||
      upper.indexOf("BATT") >= 0 ||
      upper.indexOf("BATTERY") >= 0 ||
      upper.indexOf("POWER") >= 0 ||
      upper.indexOf("CHARGE") >= 0) {
    return false;
  }
  return true;
}

bool clearModeStatusActive() {
  return shardStatus == ">CLEAR TASK";
}

void disarmClearModeState(bool requireRelease) {
  clearModeActive = false;
  clearModeReleaseRequired = requireRelease;
  renderedSelectedTaskIndex = -1;
  shardTaskRedrawRequested = true;
}

bool usbConsoleConnected() {
#if ARDUINO_USB_CDC_ON_BOOT
  return static_cast<bool>(Serial);
#else
  return false;
#endif
}

void applyBleIdlePower() {
  NimBLEDevice::setPower(TPOD_BLE_IDLE_TX_POWER);
}

void applyBleActivePower() {
  NimBLEDevice::setPower(TPOD_BLE_ACTIVE_TX_POWER);
}

void updateBleConnectionParams(uint16_t minInterval,
                               uint16_t maxInterval,
                               uint16_t latency,
                               uint16_t supervisionTimeout) {
  if (bleServer == nullptr || activeConnHandle == 0) {
    return;
  }
  bleServer->updateConnParams(activeConnHandle, minInterval, maxInterval, latency, supervisionTimeout);
}

void applyBleIdleConnectionParams() {
  updateBleConnectionParams(kBleConnIdleMinInterval,
                            kBleConnIdleMaxInterval,
                            kBleConnIdleLatency,
                            kBleConnIdleTimeout);
}

void applyBleActiveConnectionParams() {
  updateBleConnectionParams(kBleConnActiveMinInterval,
                            kBleConnActiveMaxInterval,
                            kBleConnActiveLatency,
                            kBleConnActiveTimeout);
}

void startBleAdvertising(bool fast) {
  NimBLEAdvertising *advertising = NimBLEDevice::getAdvertising();
  if (!bleAdvertisingConfigured) {
    advertising->setName(kDeviceName);
    advertising->addServiceUUID(kServiceUuid);
    bleAdvertisingConfigured = true;
  }
  advertising->setMinInterval(fast ? kBleAdvFastMinInterval : kBleAdvSlowMinInterval);
  advertising->setMaxInterval(fast ? kBleAdvFastMaxInterval : kBleAdvSlowMaxInterval);
  advertising->start();
}

void setBacklightDuty(uint8_t duty) {
  if (!backlightPwmAttached) {
    ledcAttachPin(TFT_BLK_PIN, kBacklightPwmChannel);
    backlightPwmAttached = true;
  }
  const uint8_t outputDuty = TFT_BLK_ACTIVE ? duty : static_cast<uint8_t>(255 - duty);
  ledcWrite(kBacklightPwmChannel, outputDuty);
  appliedBacklightDuty = duty;
  backlightDutyApplied = true;
}

void forceBacklightOff() {
  setBacklightDuty(0);
}

void hardResetDisplayPanel() {
#if TFT_CS_PIN >= 0
  pinMode(TFT_CS_PIN, OUTPUT);
  digitalWrite(TFT_CS_PIN, HIGH);
#endif
#if TFT_DC_PIN >= 0
  pinMode(TFT_DC_PIN, OUTPUT);
  digitalWrite(TFT_DC_PIN, LOW);
#endif
#if TFT_SCLK_PIN >= 0
  pinMode(TFT_SCLK_PIN, OUTPUT);
  digitalWrite(TFT_SCLK_PIN, LOW);
#endif
#if TFT_MOSI_PIN >= 0
  pinMode(TFT_MOSI_PIN, OUTPUT);
  digitalWrite(TFT_MOSI_PIN, LOW);
#endif
#if TFT_RST_PIN >= 0
  pinMode(TFT_RST_PIN, OUTPUT);
  digitalWrite(TFT_RST_PIN, LOW);
  delay(kDisplayResetLowMs);
  digitalWrite(TFT_RST_PIN, HIGH);
  delay(kDisplayResetHighMs);
#endif
#if TFT_DC_PIN >= 0
  digitalWrite(TFT_DC_PIN, HIGH);
#endif
}

void restoreDisplayControllerState() {
  tft.setColorDepth(16);
  tft.setSwapBytes(false);
  tft.invertDisplay(false);
  tft.setRotation(TFT_ROTATION);
  tft.wakeup();
  tft.setBrightness(255);
  resetTextState(tft);
}

void resetDisplayRenderState() {
  hasRenderedFaceGrid = false;
  renderedFaceState = "";
  renderedShardStatus = "";
  renderedSelectedTaskIndex = -1;
  batteryIndicatorVisible = false;
  batteryIndicatorRedrawRequested = true;
}

void reinitializeDisplayController(bool enableBacklight = true) {
  forceBacklightOff();
  delay(80);
  hardResetDisplayPanel();
  delay(80);
  hardResetDisplayPanel();
  tft.init();
  restoreDisplayControllerState();
  setupTextSprites();
  tft.fillScreen(TFT_BLACK);
  delay(20);
  tft.fillScreen(TFT_BLACK);
  resetDisplayRenderState();
  displaySleeping = false;
  displayDimmed = false;
  displayOutputBlanked = false;
  if (enableBacklight) {
    setBacklightDuty(TFT_BACKLIGHT_ACTIVE_DUTY);
  } else {
    forceBacklightOff();
  }
  Serial.println("Display controller reinitialized");
}

void updateDisplayPower() {
  const unsigned long now = millis();
  const bool staySoftAwake = displayShouldStaySoftAwake();
  const bool stayFullyAwake = displayShouldStayFullyAwake();
  if (displayWakeRequested) {
    displayWakeRequested = false;
    lastDisplayActivityAt = now;
    displayWakeGuardUntil = now + kDisplayWakeGuardMs;
    displayDimmed = false;
    if (displaySleeping || displayOutputBlanked) {
      restoreDisplayFromSleep();
    } else {
      setBacklightDuty(TFT_BACKLIGHT_ACTIVE_DUTY);
    }
    return;
  }

  if (displayWakeGuardUntil != 0) {
    if (static_cast<long>(now - displayWakeGuardUntil) < 0) {
      if (!displaySleeping && !displayOutputBlanked) {
        setBacklightDuty(TFT_BACKLIGHT_ACTIVE_DUTY);
      }
      return;
    }
    displayWakeGuardUntil = 0;
  }

  if (stayFullyAwake) {
    lastDisplayActivityAt = now;
    if (displaySleeping || displayOutputBlanked) {
      restoreDisplayFromSleep();
    } else if (displayDimmed) {
      setBacklightDuty(TFT_BACKLIGHT_ACTIVE_DUTY);
      displayDimmed = false;
      Serial.println("Display backlight active");
    } else {
      setBacklightDuty(TFT_BACKLIGHT_ACTIVE_DUTY);
    }
    return;
  }

  if (displayHoldActive()) {
    lastDisplayActivityAt = now;
    if (displayDimmed) {
      setBacklightDuty(TFT_BACKLIGHT_ACTIVE_DUTY);
      displayDimmed = false;
    }
    return;
  }

  if (!displaySleeping && !displayDimmed &&
      now - lastDisplayActivityAt >= kDisplayDimAfterMs) {
    if (staySoftAwake && kConnectedIdleBacklightDuty > 0) {
      setBacklightDuty(kConnectedIdleBacklightDuty);
      displayDimmed = true;
      Serial.println("Display backlight dim");
      return;
    }
    if (TFT_BACKLIGHT_IDLE_DUTY == 0) {
      blankDisplayForSleep();
      displaySleeping = true;
      displayDimmed = false;
      Serial.println("Display sleep");
      return;
    } else {
      setBacklightDuty(TFT_BACKLIGHT_IDLE_DUTY);
      displayDimmed = true;
      Serial.println("Display backlight dim");
    }
  }

  if (!displaySleeping &&
      now - lastDisplayActivityAt >= kDisplaySleepAfterMs) {
    if (staySoftAwake) {
      return;
    }
    blankDisplayForSleep();
    displaySleeping = true;
    displayDimmed = false;
    Serial.println("Display sleep");
    return;
  }

  if ((displaySleeping || (displayDimmed && TFT_BACKLIGHT_IDLE_DUTY == 0)) &&
      !displayHoldActive()) {
    forceBacklightOff();
  }
}

void enterDeepSleep() {
  const uint64_t wakeMask = (1ULL << BUTTON_PREV_PIN) |
                            (1ULL << BUTTON_NEXT_PIN) |
                            (1ULL << BUTTON_CLEAR_PIN);
  const esp_err_t wakeResult = esp_sleep_enable_ext1_wakeup(wakeMask, ESP_EXT1_WAKEUP_ANY_LOW);
  if (wakeResult != ESP_OK) {
    Serial.printf("Deep sleep wake setup failed: %d\n", static_cast<int>(wakeResult));
    lastDisplayActivityAt = millis();
    return;
  }

  blankDisplayForSleep();
  Serial.println("Entering deep sleep; press any TPOD button to wake");
  Serial.flush();
  esp_deep_sleep_start();
}

bool externalPowerRecentlySeen() {
  return lastExternalPowerSeenAt != 0 &&
         millis() - lastExternalPowerSeenAt < kExternalPowerSleepHoldMs;
}

void updateDeepSleep() {
  if (displayHoldActive() ||
      anyButtonHeld() ||
      (pendingRecording && !pendingRecordingPersisted)) {
    return;
  }
  refreshBatteryStatusIfNeeded();
  if (batteryStatus.externalPower ||
      bleClientConnected ||
      externalPowerRecentlySeen() ||
      usbConsoleConnected()) {
    return;
  }
  if (millis() - lastDisplayActivityAt >= kDeepSleepAfterMs) {
    enterDeepSleep();
  }
}

void updateBleConnectionHealth() {
  if (!bleClientConnected || lastBleActivityAt == 0 ||
      millis() - lastBleActivityAt < kBleHeartbeatTimeoutMs) {
    return;
  }

  Serial.println("BLE heartbeat timed out; restarting advertising");
  lastBleActivityAt = millis();
  if (bleServer != nullptr && activeConnHandle != 0) {
    bleServer->disconnect(activeConnHandle);
  } else {
    bleClientConnected = false;
    startBleAdvertising(pendingRecording && dataPacketCount > 0);
  }
}

void setupTextSprites() {
  consoleSprite.deleteSprite();
  taskSpriteJa.deleteSprite();
  taskSpriteEn.deleteSprite();
  lowerSprite.deleteSprite();

  consoleSprite.setColorDepth(16);
  consoleSprite.createSprite(TFT_WIDTH, kConsoleSpriteHeight);
  resetTextState(consoleSprite);

  taskSpriteJa.setColorDepth(16);
  taskSpriteJa.createSprite(TFT_WIDTH, kTaskSpriteJaHeight);
  resetTextState(taskSpriteJa);

  taskSpriteEn.setColorDepth(16);
  taskSpriteEn.createSprite(TFT_WIDTH, kTaskSpriteEnHeight);
  resetTextState(taskSpriteEn);

  lowerSprite.setColorDepth(16);
  lowerSprite.createSprite(TFT_WIDTH, TFT_HEIGHT - kMainDividerY);
  resetTextState(lowerSprite);
}

bool shardEnglishMode() {
  return shardLanguage == "en";
}

const char *defaultTaskText() {
  return shardEnglishMode() ? "WAITING FOR TASKS" : "タスク待機中";
}

const char *localizedText(const char *jaText, const char *enText) {
  return shardEnglishMode() ? enText : jaText;
}

bool isWaitingTaskText(const String &text) {
  return text.length() == 0 ||
         text == "タスク待機中" ||
         text == "Waiting for tasks" ||
         text == "WAITING FOR TASKS";
}

void applyLanguageFromState() {
  const int sep = shardState.indexOf(':');
  if (sep < 0) {
    return;
  }
  const String lang = shardState.substring(sep + 1);
  shardState = shardState.substring(0, sep);
  if (lang == "en" || lang == "ja") {
    shardLanguage = lang;
  }
  if (shardState.length() == 0) {
    shardState = "idle";
  }
}

bool parseTpodLanguageMessage(const std::string &value) {
  if (value.compare(0, strlen(kTpodLanguagePrefix), kTpodLanguagePrefix) != 0) {
    return false;
  }
  String language = String(value.c_str() + strlen(kTpodLanguagePrefix));
  language.trim();
  language.toLowerCase();
  if (language != "en" && language != "ja") {
    return true;
  }
  if (language == shardLanguage) {
    return true;
  }

  const bool replaceWaitingText = isWaitingTaskText(shardTask);
  shardLanguage = language;
  if (replaceWaitingText) {
    shardTask = defaultTaskText();
  }
  shardFaceRedrawRequested = true;
  startConsoleAnimation(true);
  shardTaskRedrawRequested = true;
  shardRedrawRequested = !shardScreenActive;
  saveShardSnapshot();
  requestDisplayWake();
  Serial.printf("TPOD language changed: %s\n", shardLanguage.c_str());
  return true;
}

void drawProgressBar(int progress) {
  progress = constrain(progress, 0, 100);
  const int x = 42;
  const int y = 132;
  const int w = 156;
  tft.drawRect(x, y, w, 8, dimGreen());
  tft.fillRect(x + 1, y + 1, w - 2, 6, TFT_BLACK);
  tft.fillRect(x + 1, y + 1, (w - 2) * progress / 100, 6, terminalGreen());
}

void drawStatus(const char *status, const char *detail = nullptr, int progress = -1) {
  tft.fillScreen(TFT_BLACK);
  tft.setTextWrap(false, false);
  tft.setTextColor(terminalGreen(), TFT_BLACK);
  tft.setFont(&fonts::efontJA_16);
  tft.setTextSize(1);
  tft.setCursor(42, 74);
  tft.print(status);

  if (detail != nullptr && detail[0] != '\0') {
    tft.setFont(&fonts::efontJA_12);
    tft.setTextColor(dimGreen(), TFT_BLACK);
    tft.setCursor(42, 104);
    tft.print(detail);
  }

  if (progress >= 0) {
    drawProgressBar(progress);
  }
}

size_t utf8CharLen(char first) {
  const uint8_t c = static_cast<uint8_t>(first);
  if ((c & 0x80) == 0) {
    return 1;
  }
  if ((c & 0xe0) == 0xc0) {
    return 2;
  }
  if ((c & 0xf0) == 0xe0) {
    return 3;
  }
  if ((c & 0xf8) == 0xf0) {
    return 4;
  }
  return 1;
}

int circleTextX(int y, int padding = 8) {
  const float dy = fabsf(static_cast<float>(y - 120));
  const float radius = 116.0f;
  if (dy >= radius) {
    return 54;
  }
  const float halfWidth = sqrtf(radius * radius - dy * dy);
  return max(12, static_cast<int>(120.0f - halfWidth) + padding);
}

String stripTaskId(String line) {
  const int sep = line.indexOf('\x1f');
  if (sep >= 0 && sep + 1 < line.length()) {
    line = line.substring(sep + 1);
  }
  line.trim();
  return line;
}

String taskLineAt(int target) {
  if (target < 0) {
    return "";
  }

  String tasks = shardTask;
  tasks.replace("\r", "\n");
  int index = 0;
  while (tasks.length() > 0) {
    const int nl = tasks.indexOf('\n');
    String line = nl >= 0 ? tasks.substring(0, nl) : tasks;
    tasks = nl >= 0 ? tasks.substring(nl + 1) : "";
    line.trim();
    if (line.length() == 0) {
      continue;
    }
    if (index == target) {
      return line;
    }
    ++index;
  }
  return "";
}

int taskLineCount() {
  if (isWaitingTaskText(shardTask)) {
    return 0;
  }

  int count = 0;
  String tasks = shardTask;
  tasks.replace("\r", "\n");
  while (tasks.length() > 0) {
    const int nl = tasks.indexOf('\n');
    String line = nl >= 0 ? tasks.substring(0, nl) : tasks;
    tasks = nl >= 0 ? tasks.substring(nl + 1) : "";
    line.trim();
    if (line.length() > 0) {
      ++count;
    }
  }
  return count;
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

String taskIdAt(int index) {
  String line = taskLineAt(index);
  const int sep = line.indexOf('\x1f');
  if (sep <= 0) {
    return "";
  }
  return line.substring(0, sep);
}

int taskAreaTop() {
  return popupActive ? kPopupTaskAreaTopY : kTaskAreaTopY;
}

int taskLineHeight() {
  return shardEnglishMode() ? 20 : kTaskLineHeight;
}

int taskTextLineHeight() {
  return shardEnglishMode() ? 18 : 15;
}

void applyTaskFont() {
  tft.setFont(shardEnglishMode() ? &fonts::efontJA_16 : &fonts::efontJA_12);
  tft.setTextSize(1);
  tft.setTextWrap(false, false);
}

int taskYForIndex(int index) {
  return taskAreaTop() + index * taskLineHeight();
}

template <typename Canvas>
String fitUtf8ToWidth(Canvas &canvas, const String &text, int maxWidth) {
  if (maxWidth <= 0 || text.length() == 0) {
    return "";
  }
  if (canvas.textWidth(text) <= maxWidth) {
    return text;
  }

  const String suffix = "...";
  const int suffixWidth = canvas.textWidth(suffix);
  if (suffixWidth >= maxWidth) {
    return "";
  }

  String fitted = "";
  size_t i = 0;
  while (i < static_cast<size_t>(text.length())) {
    const size_t charLen = min(utf8CharLen(text.charAt(i)), static_cast<size_t>(text.length()) - i);
    const String next = fitted + text.substring(i, i + charLen);
    if (canvas.textWidth(next) + suffixWidth > maxWidth) {
      break;
    }
    fitted = next;
    i += charLen;
  }
  fitted.trim();
  return fitted.length() > 0 ? fitted + suffix : "";
}

template <typename Canvas>
void drawWrappedUtf8To(Canvas &canvas, const String &text, int x, int y, int maxWidth, int lineHeight, int maxLines, uint16_t color) {
  if (maxWidth <= 0 || maxLines <= 0) {
    return;
  }
  canvas.setTextWrap(false, false);
  canvas.setTextColor(color, TFT_BLACK);
  String line = "";
  int lines = 0;
  size_t i = 0;
  while (i < static_cast<size_t>(text.length()) && lines < maxLines) {
    const char first = text.charAt(i);
    if (first == '\n') {
      canvas.setCursor(x, y + lines * lineHeight);
      canvas.print(fitUtf8ToWidth(canvas, line, maxWidth));
      line = "";
      ++lines;
      ++i;
      continue;
    }

    const size_t charLen = min(utf8CharLen(first), static_cast<size_t>(text.length()) - i);
    const String chunk = text.substring(i, i + charLen);
    const String next = line + chunk;
    if (line.length() > 0 && canvas.textWidth(next) > maxWidth) {
      canvas.setCursor(x, y + lines * lineHeight);
      canvas.print(fitUtf8ToWidth(canvas, line, maxWidth));
      line = chunk;
      ++lines;
      if (lines >= maxLines) {
        break;
      }
    } else {
      line = next;
    }
    i += charLen;
  }

  if (line.length() > 0 && lines < maxLines) {
    canvas.setCursor(x, y + lines * lineHeight);
    canvas.print(fitUtf8ToWidth(canvas, line, maxWidth));
  }
}

void drawWrappedUtf8(const String &text, int x, int y, int maxWidth, int lineHeight, int maxLines, uint16_t color) {
  drawWrappedUtf8To(tft, text, x, y, maxWidth, lineHeight, maxLines, color);
}

bool faceStateIs(const char *candidate) {
  return shardState == candidate;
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
  return 350;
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

void plotPencilPoint(bool grid[kFaceRows][kFaceCols], int tx, int ty, int dx, int dy) {
  plotFacePixel(grid, tx + dx, ty + dy);
}

void plotPencil(bool grid[kFaceRows][kFaceCols], int tx, int ty, int pose) {
  const int yShift = pose == 2 ? -1 : 0;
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
    static constexpr int orbit[][2] = {
        {9, 0}, {14, 1}, {18, 4}, {19, 8}, {16, 12},
        {10, 13}, {4, 12}, {0, 8}, {1, 4}, {4, 1},
    };
    const int start = frame % (sizeof(orbit) / sizeof(orbit[0]));
    for (int i = 0; i < 4; ++i) {
      const int index = (start + i) % (sizeof(orbit) / sizeof(orbit[0]));
      plotFacePixel(grid, orbit[index][0], orbit[index][1]);
    }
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
  if (displaySleeping || (displayDimmed && !force)) {
    return;
  }

  const int frameCount = faceFrameCount();
  if (shardFaceFrame >= frameCount) {
    shardFaceFrame = 0;
  }

  if (force || renderedFaceState != shardState) {
    renderedFaceState = shardState;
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
                     kFaceCell, kFaceCell, grid[y][x] ? terminalGreen() : TFT_BLACK);
        renderedFaceGrid[y][x] = grid[y][x];
      }
    }
  }
  tft.endWrite();
  hasRenderedFaceGrid = true;

  shardFaceFrame = (shardFaceFrame + 1) % frameCount;
  nextShardFaceAt = millis() + faceFrameInterval();
}

int batteryPercentFromMv(uint16_t millivolts) {
  struct BatteryPoint {
    uint16_t mv;
    uint8_t percent;
  };

  static constexpr BatteryPoint kCurve[] = {
      {4200, 100},
      {4100, 80},
      {4000, 55},
      {3900, 30},
      {3850, 12},
      {3800, 8},
      {3700, 6},
      {3600, 3},
      {3500, 1},
      {3300, 0},
  };

  if (millivolts >= kCurve[0].mv) {
    return kCurve[0].percent;
  }
  const size_t last = sizeof(kCurve) / sizeof(kCurve[0]) - 1;
  if (millivolts <= kCurve[last].mv) {
    return kCurve[last].percent;
  }

  for (size_t i = 0; i < last; ++i) {
    const BatteryPoint high = kCurve[i];
    const BatteryPoint low = kCurve[i + 1];
    if (millivolts <= high.mv && millivolts >= low.mv) {
      const uint16_t mvSpan = high.mv - low.mv;
      const uint8_t pctSpan = high.percent - low.percent;
      if (mvSpan == 0) {
        return low.percent;
      }
      return low.percent + static_cast<int>(
                               (static_cast<uint32_t>(millivolts - low.mv) * pctSpan + mvSpan / 2) /
                               mvSpan);
    }
  }
  return 0;
}

bool syncedBatteryPercentValid() {
  return syncedBatteryPercent >= 0 && millis() - lastBatterySyncAt <= kBatterySyncStaleMs;
}

int displayBatteryPercent() {
  if (!batteryStatus.valid) {
    return -1;
  }
  // The PM1 charge rail holds VBAT near 4.15 V across a wide state-of-charge
  // range. Never present that voltage-derived 96-98% as real capacity.
  if (batteryStatus.externalPower) {
    return syncedBatteryPercentValid() ? syncedBatteryPercent : -1;
  }
  return batteryPercentFromMv(batteryStatus.vbatMv);
}

String batteryVoltageText() {
  if (!batteryStatus.valid) {
    return "--";
  }
  return String(static_cast<float>(batteryStatus.vbatMv) / 1000.0f, 2) + "V";
}

void drawChargingIndicator(bool force = false) {
  const bool visible = batteryStatus.valid && batteryStatus.externalPower;
  if (!force && !batteryIndicatorRedrawRequested && batteryIndicatorVisible == visible) {
    return;
  }

  constexpr int kIndicatorX = 158;
  constexpr int kIndicatorY = 12;
  constexpr int kIndicatorWidth = 76;
  constexpr int kIndicatorHeight = 24;
  tft.fillRect(kIndicatorX, kIndicatorY, kIndicatorWidth, kIndicatorHeight, TFT_BLACK);

  if (visible) {
    const uint16_t color = terminalAmber();
    const int plugX = kIndicatorX + 3;
    const int plugY = kIndicatorY + 7;
    tft.drawLine(plugX + 2, plugY, plugX + 2, plugY - 4, color);
    tft.drawLine(plugX + 7, plugY, plugX + 7, plugY - 4, color);
    tft.drawRect(plugX, plugY, 10, 8, color);
    tft.drawLine(plugX + 5, plugY + 8, plugX + 5, plugY + 12, color);
    tft.drawLine(plugX + 2, plugY + 12, plugX + 8, plugY + 12, color);
    tft.setFont(&fonts::Font0);
    tft.setTextDatum(textdatum_t::top_left);
    tft.setTextColor(color, TFT_BLACK);
    String label = "CHG";
    const int percent = displayBatteryPercent();
    if (percent >= 0) {
      label += " ";
      label += String(percent);
      label += "%";
    }
    tft.drawString(label, kIndicatorX + 18, kIndicatorY + 6);
  }

  batteryIndicatorVisible = visible;
  batteryIndicatorRedrawRequested = false;
}

bool handleBatterySyncCommand(const std::string &value) {
  constexpr const char *kBatterySyncPrefix = "BATSYNC|";
  if (value.compare(0, strlen(kBatterySyncPrefix), kBatterySyncPrefix) != 0) {
    return false;
  }

  const size_t pctField = value.find("pct=");
  if (pctField == std::string::npos) {
    return true;
  }

  size_t pos = pctField + 4;
  if (value.compare(pos, 7, "unknown") == 0 ||
      value.compare(pos, 2, "--") == 0 ||
      value.compare(pos, 2, "na") == 0) {
    syncedBatteryPercent = -1;
    lastBatterySyncAt = 0;
    batteryIndicatorRedrawRequested = true;
    Serial.println("Phone battery sync cleared; charging display is CHG");
    return true;
  }
  int pct = 0;
  bool parsed = false;
  while (pos < value.size() && isdigit(static_cast<unsigned char>(value[pos]))) {
    parsed = true;
    pct = pct * 10 + (value[pos] - '0');
    ++pos;
  }
  if (!parsed) {
    return true;
  }

  if (pct < 0) {
    pct = 0;
  } else if (pct > 100) {
    pct = 100;
  }
  if (syncedBatteryPercent != pct || !syncedBatteryPercentValid()) {
    syncedBatteryPercent = pct;
    lastBatterySyncAt = millis();
    batteryIndicatorRedrawRequested = true;
  } else {
    lastBatterySyncAt = millis();
  }
  Serial.printf("Phone battery sync received: %d%%\n", pct);
  return true;
}

void inferShardStateFromStatus() {
  const String s = shardStatus;
  if (s.indexOf("ERROR") >= 0) {
    shardState = "error";
  } else if (s.indexOf("LISTENING") >= 0 || s.indexOf("REC") >= 0 || s.indexOf("録音") >= 0) {
    shardState = "rec";
  } else if (s.indexOf("SENDING") >= 0) {
    shardState = "send";
  } else if (s.indexOf("TRANSCRIB") >= 0 || s.indexOf("DETECTED") >= 0) {
    shardState = "transcribe";
  } else if (s.indexOf("ANALYZ") >= 0 ||
             s.indexOf("SEARCH") >= 0 ||
             s.indexOf("ENCODING") >= 0) {
    shardState = "search";
  } else if (s.indexOf("CONFIRM") >= 0 || s.indexOf("HEARD") >= 0) {
    shardState = "talk";
  } else if (s.indexOf("ADDED") >= 0) {
    shardState = "write";
  } else if (s.indexOf("CANCEL") >= 0) {
    shardState = "cancel";
  } else if (s.indexOf("CLEAR") >= 0) {
    shardState = "idle";
  } else if (s.indexOf("READY") >= 0) {
    shardState = "idle";
  }
}

bool statusUsesDotLoop(const String &status) {
  return status.indexOf("LISTENING") >= 0 ||
         status.indexOf("ENCODING") >= 0 ||
         status.indexOf("SENDING") >= 0 ||
         status.indexOf("TRANSCRIB") >= 0 ||
         status.indexOf("DETECTED") >= 0 ||
         status.indexOf("ANALYZ") >= 0 ||
         status.indexOf("SEARCH") >= 0;
}

void requestFullRedrawForSendTransition(const String &previousState) {
  if (previousState == shardState) {
    return;
  }
  if (previousState != "send" && shardState != "send") {
    return;
  }
  hasRenderedFaceGrid = false;
  renderedFaceState = "";
  renderedShardStatus = "";
  shardFaceRedrawRequested = true;
  shardConsoleRedrawRequested = true;
}

size_t nextConsoleRevealBoundary(const String &text, size_t index) {
  if (index >= static_cast<size_t>(text.length())) {
    return text.length();
  }
  const size_t charLen = utf8CharLen(text.charAt(index));
  return min(index + charLen, static_cast<size_t>(text.length()));
}

void startConsoleAnimation(bool force = false) {
  if (!force && consoleAnimBase == shardStatus && (consoleTypeActive || consoleDotLoopActive)) {
    return;
  }

  consoleAnimBase = shardStatus;
  consoleRevealBytes = consoleAnimBase.startsWith(">") ? 1 : 0;
  consoleRevealBytes = min(consoleRevealBytes, static_cast<size_t>(consoleAnimBase.length()));
  consoleRenderedText = consoleAnimBase.substring(0, consoleRevealBytes);
  consoleTypeActive = consoleRevealBytes < static_cast<size_t>(consoleAnimBase.length());
  consoleDotLoopActive = statusUsesDotLoop(consoleAnimBase);
  consoleDotCount = 0;
  nextConsoleAnimAt = millis() + kConsoleTypeIntervalMs;
  shardConsoleRedrawRequested = true;
}

String currentConsoleText() {
  if (consoleTypeActive || consoleDotLoopActive || consoleRenderedText.length() > 0) {
    return consoleRenderedText;
  }
  return shardStatus;
}

void drawConsoleStatusOnly(bool force = false) {
  if (!shardScreenActive || displaySleeping || (displayDimmed && !force)) {
    return;
  }
  const String text = currentConsoleText();
  if (!force && renderedShardStatus == text) {
    shardConsoleRedrawRequested = false;
    return;
  }

  consoleSprite.fillSprite(TFT_BLACK);
  resetTextState(consoleSprite);
  consoleSprite.setFont(&fonts::efontJA_16);
  consoleSprite.setTextSize(1);
  const int statusX = circleTextX(kStatusTextY, 10);
  drawWrappedUtf8To(consoleSprite,
                    text,
                    statusX,
                    kStatusTextY - kConsoleTopY,
                    TFT_WIDTH - statusX * 2,
                    18,
                    1,
                    terminalGreen());
  consoleSprite.pushSprite(0, kConsoleTopY);

  if (!popupActive) {
    tft.drawFastHLine(34, kMainDividerY, 172, dimGreen());
  }

  renderedShardStatus = text;
  shardConsoleRedrawRequested = false;
}

void updateConsoleAnimationIfNeeded() {
  if (!shardScreenActive || !displayCanDraw()) {
    return;
  }
  if (!consoleTypeActive && !consoleDotLoopActive) {
    return;
  }

  const unsigned long now = millis();
  if (now < nextConsoleAnimAt) {
    return;
  }

  if (consoleTypeActive) {
    consoleRevealBytes = nextConsoleRevealBoundary(consoleAnimBase, consoleRevealBytes);
    consoleRenderedText = consoleAnimBase.substring(0, consoleRevealBytes);
    if (consoleRevealBytes >= static_cast<size_t>(consoleAnimBase.length())) {
      consoleTypeActive = false;
      nextConsoleAnimAt = now + (consoleDotLoopActive ? kConsoleDotIntervalMs : kConsoleTypeIntervalMs);
    } else {
      nextConsoleAnimAt = now + kConsoleTypeIntervalMs;
    }
    drawConsoleStatusOnly(false);
    return;
  }

  if (consoleDotLoopActive) {
    consoleDotCount = (consoleDotCount + 1) % 4;
    consoleRenderedText = consoleAnimBase;
    for (uint8_t i = 0; i < consoleDotCount; ++i) {
      consoleRenderedText += ".";
    }
    nextConsoleAnimAt = now + kConsoleDotIntervalMs;
    drawConsoleStatusOnly(false);
  }
}

void pumpTransferUi() {
  updateConsoleAnimationIfNeeded();
  if (shardScreenActive && displayCanDraw() && millis() >= nextShardFaceAt) {
    drawDotFace();
  }
}

void pumpTransferUiFor(unsigned long durationMs) {
  const unsigned long startedAt = millis();
  while (millis() - startedAt < durationMs) {
    pumpTransferUi();
    delay(5);
  }
}

template <typename Canvas>
void drawTaskRowContent(Canvas &canvas, int index, const String &text, bool selected, bool prompt, int drawY) {
  if (index < 0 || index >= kTaskMaxVisible) {
    return;
  }
  const int absoluteY = taskYForIndex(index);
  if (absoluteY > TFT_HEIGHT - 12) {
    return;
  }

  int x = circleTextX(absoluteY, 10);
  int w = TFT_WIDTH - x * 2;
  resetTextState(canvas);
  canvas.setFont(shardEnglishMode() ? &fonts::efontJA_16 : &fonts::efontJA_12);
  canvas.setTextSize(1);

  if (prompt) {
    canvas.setTextColor(terminalGreen(), TFT_BLACK);
    canvas.setCursor(max(2, x - 10), drawY);
    canvas.print(">");
  } else if (selected) {
    const int midY = taskLineHeight() / 2;
    canvas.fillTriangle(max(2, x - 10), drawY + midY - 4,
                        max(2, x - 10), drawY + midY + 4,
                        max(8, x - 3), drawY + midY,
                        terminalGreen());
    x += 10;
    w -= 10;
  }

  if (prompt) {
    x += 10;
    w -= 10;
  }
  drawWrappedUtf8To(canvas,
                    text,
                    x,
                    drawY,
                    w,
                    taskTextLineHeight(),
                    1,
                    selected || prompt ? terminalGreen() : dimGreen());
}

void drawTaskRow(int index, const String &text, bool selected, bool prompt) {
  if (index < 0 || index >= kTaskMaxVisible) {
    return;
  }
  int y = taskYForIndex(index);
  if (y > TFT_HEIGHT - 12) {
    return;
  }

  LGFX_Sprite &rowSprite = shardEnglishMode() ? taskSpriteEn : taskSpriteJa;
  rowSprite.fillSprite(TFT_BLACK);
  drawTaskRowContent(rowSprite, index, text, selected, prompt, 0);
  rowSprite.pushSprite(0, y);
}

void drawTaskSelectionChange(int previousIndex, int currentIndex) {
  if (previousIndex >= 0 && previousIndex < kTaskMaxVisible) {
    drawTaskRow(previousIndex, stripTaskId(taskLineAt(previousIndex)), false, false);
  }
  if (currentIndex >= 0 && currentIndex < kTaskMaxVisible && currentIndex != previousIndex) {
    drawTaskRow(currentIndex, stripTaskId(taskLineAt(currentIndex)), true, false);
  }
  renderedSelectedTaskIndex = currentIndex;
}

void stopTaskAddAnimation(bool redrawFinal = true) {
  const int index = taskAddAnimIndex;
  taskAddAnimActive = false;
  taskAddAwaitPromptClear = false;
  taskAddAnimIndex = -1;
  taskAddAnimText = "";
  taskAddRenderedText = "";
  taskAddRevealBytes = 0;
  if (redrawFinal && index >= 0) {
    drawTaskRow(index, stripTaskId(taskLineAt(index)), clearModeActive && index == selectedTaskIndex, false);
  }
}

void startTaskAddAnimation(int index) {
  taskAddAnimText = stripTaskId(taskLineAt(index));
  if (taskAddAnimText.length() == 0 || index < 0 || index >= kTaskMaxVisible) {
    stopTaskAddAnimation(false);
    return;
  }
  taskAddAnimIndex = index;
  taskAddRenderedText = "";
  taskAddRevealBytes = 0;
  taskAddAnimActive = true;
  taskAddAwaitPromptClear = false;
  nextTaskAddAnimAt = millis() + kTaskTypeIntervalMs;
}

void updateTaskAddAnimationIfNeeded() {
  if (!taskAddAnimActive || recording || sending) {
    return;
  }
  const unsigned long now = millis();
  if (now < nextTaskAddAnimAt) {
    return;
  }

  if (taskAddAwaitPromptClear) {
    stopTaskAddAnimation(true);
    return;
  }

  taskAddRevealBytes = nextConsoleRevealBoundary(taskAddAnimText, taskAddRevealBytes);
  taskAddRenderedText = taskAddAnimText.substring(0, taskAddRevealBytes);
  drawTaskRow(taskAddAnimIndex, taskAddRenderedText, false, true);

  if (taskAddRevealBytes >= static_cast<size_t>(taskAddAnimText.length())) {
    taskAddAwaitPromptClear = true;
    nextTaskAddAnimAt = now + kTaskPromptClearMs;
  } else {
    nextTaskAddAnimAt = now + kTaskTypeIntervalMs;
  }
}

int popupLineX() {
  return circleTextX(76, 10);
}

int popupLineWidth() {
  const int x = popupLineX();
  return TFT_WIDTH - x * 2;
}

int popupProgressWidth() {
  if (!popupActive || popupDurationMs == 0) {
    return 0;
  }
  const unsigned long elapsed = millis() - popupStartedAt;
  const int w = popupLineWidth();
  if (elapsed >= popupDurationMs) {
    return w;
  }
  return static_cast<int>(static_cast<uint64_t>(w) * elapsed / popupDurationMs);
}

template <typename Canvas>
void drawPopupProgressShape(Canvas &canvas, int originY, int progress) {
  const int x = popupLineX();
  const int y = kPopupProgressY - originY;
  const int w = popupLineWidth();
  canvas.fillRect(x, y, w, 4, dimGreen());
  canvas.fillRect(x, y, progress, 4, terminalGreen());
}

void drawPopupProgress(bool force = false) {
  if (!popupActive) {
    return;
  }
  const int progress = popupProgressWidth();
  if (!force && progress == popupRenderedProgress) {
    return;
  }
  drawPopupProgressShape(tft, 0, progress);
  popupRenderedProgress = progress;
  nextPopupProgressAt = millis() + 35;
}

void drawTpodLowerArea() {
  if (!displayCanDraw()) {
    return;
  }

  lowerSprite.fillSprite(TFT_BLACK);
  resetTextState(lowerSprite);

  if (popupActive) {
    popupRenderedProgress = -1;
    const int progress = popupProgressWidth();
    drawPopupProgressShape(lowerSprite, kMainDividerY, progress);
    popupRenderedProgress = progress;
    nextPopupProgressAt = millis() + 35;
    applyTaskFont();
    const int popupY = kPopupTextY;
    const int popupX = circleTextX(popupY, 10);
    lowerSprite.setFont(shardEnglishMode() ? &fonts::efontJA_16 : &fonts::efontJA_12);
    lowerSprite.setTextSize(1);
    drawWrappedUtf8To(lowerSprite,
                      popupText,
                      popupX,
                      popupY - kMainDividerY,
                      TFT_WIDTH - popupX * 2,
                      taskTextLineHeight(),
                      2,
                      terminalGreen());
    lowerSprite.drawFastHLine(34, kPopupDividerY - kMainDividerY, 172, dimGreen());
  } else {
    lowerSprite.drawFastHLine(34, 0, 172, dimGreen());
  }

  const int count = taskLineCount();
  int shown = 0;
  for (int index = 0; index < count && shown < kTaskMaxVisible; ++index) {
    String line = stripTaskId(taskLineAt(index));
    if (line.length() == 0) {
      continue;
    }
    if (taskAddAnimActive && index == taskAddAnimIndex) {
      drawTaskRowContent(lowerSprite,
                         index,
                         taskAddRenderedText,
                         false,
                         true,
                         taskYForIndex(index) - kMainDividerY);
    } else {
      drawTaskRowContent(lowerSprite,
                         index,
                         line,
                         clearModeActive && index == selectedTaskIndex,
                         false,
                         taskYForIndex(index) - kMainDividerY);
    }
    ++shown;
  }

  if (shown == 0) {
    drawTaskRowContent(lowerSprite,
                       0,
                       defaultTaskText(),
                       false,
                       false,
                       taskYForIndex(0) - kMainDividerY);
    renderedSelectedTaskIndex = -1;
  } else {
    renderedSelectedTaskIndex = clearModeActive ? selectedTaskIndex : -1;
  }
  lowerSprite.pushSprite(0, kMainDividerY);
  shardTaskRedrawRequested = false;
}

void drawTpodScreen() {
  if (!displayCanDraw()) {
    return;
  }

  shardScreenActive = true;
  shardRedrawRequested = false;
  inferShardStateFromStatus();
  clampSelectedTask();
  resetTextState(tft);
  tft.fillScreen(TFT_BLACK);
  hasRenderedFaceGrid = false;
  renderedFaceState = "";
  renderedShardStatus = "";
  drawDotFace(true);
  drawChargingIndicator(true);

  startConsoleAnimation(true);
  drawConsoleStatusOnly(true);
  drawTpodLowerArea();
  displayOutputBlanked = false;
  shardFaceRedrawRequested = false;
  shardConsoleRedrawRequested = false;
}

void blankDisplayForSleep() {
  if (clearModeActive) {
    disarmClearModeState(false);
    shardStatus = ">READY";
    inferShardStateFromStatus();
  }
  if (shardScreenActive && !displayOutputBlanked) {
    tft.fillScreen(TFT_BLACK);
    renderedShardStatus = "";
    renderedFaceState = "";
    renderedSelectedTaskIndex = -1;
    hasRenderedFaceGrid = false;
    consoleRenderedText = "";
    consoleRevealBytes = 0;
    consoleTypeActive = false;
    consoleDotLoopActive = false;
  }
  forceBacklightOff();
  tft.sleep();
  displayOutputBlanked = true;
  displaySleptWithExternalPower = batteryStatus.valid && batteryStatus.externalPower;
  displaySleptWithUsb = usbConsoleConnected();
  displayWakeGuardUntil = 0;
}

void restoreDisplayFromSleep() {
  const unsigned long startedAt = millis();
  tft.wakeup();
  tft.setBrightness(255);
  refreshBatteryStatusIfNeeded(true);
  const bool externalPowerChanged =
      displaySleptWithExternalPower != (batteryStatus.valid && batteryStatus.externalPower);
  const bool usbChanged = displaySleptWithUsb != usbConsoleConnected();
  const bool canUseDarkRedraw = shardScreenActive;
  displaySleeping = false;
  displayDimmed = false;
  displayOutputBlanked = false;
  lastDisplayActivityAt = startedAt;
  displayWakeGuardUntil = startedAt + kDisplayWakeGuardMs;
  if (canUseDarkRedraw) {
    displaySleptWithExternalPower = false;
    displaySleptWithUsb = false;
    batteryIndicatorRedrawRequested = true;
    shardScreenActive = true;
    drawTpodScreen();
    setBacklightDuty(TFT_BACKLIGHT_ACTIVE_DUTY);
    Serial.printf("Display wake redraw in %lums (pwr_changed=%d usb_changed=%d)\n",
                  millis() - startedAt,
                  externalPowerChanged ? 1 : 0,
                  usbChanged ? 1 : 0);
    return;
  }

  displaySleptWithExternalPower = false;
  displaySleptWithUsb = false;
  reinitializeDisplayController(false);
  lastDisplayActivityAt = millis();
  displayWakeGuardUntil = lastDisplayActivityAt + kDisplayWakeGuardMs;
  shardScreenActive = true;
  shardRedrawRequested = true;
  drawTpodScreen();
  setBacklightDuty(TFT_BACKLIGHT_ACTIVE_DUTY);
  Serial.printf("Display restored reset redraw in %lums\n", millis() - startedAt);
}

void updateShardStatus(const char *status) {
  const String previousState = shardState;
  const String previousStatus = shardStatus;
  shardStatus = status;
  if (clearModeActive && !clearModeStatusActive()) {
    disarmClearModeState(false);
  }
  if (previousStatus != shardStatus &&
      (!displayOutputBlanked || statusShouldWakeDisplay(shardStatus))) {
    requestDisplayWake();
  }
  inferShardStateFromStatus();
  requestFullRedrawForSendTransition(previousState);
  if (previousStatus != shardStatus || consoleAnimBase.length() == 0) {
    startConsoleAnimation(true);
  }
  if (!shardScreenActive) {
    shardRedrawRequested = true;
    return;
  }
  if (previousState != shardState) {
    shardFaceRedrawRequested = true;
  }
  shardConsoleRedrawRequested = true;
}

void initShardStorage() {
  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    nvs_flash_erase();
    nvs_flash_init();
  }
}

String nvsGetString(const char *key, const char *fallback) {
  nvs_handle_t handle;
  if (nvs_open(kPrefsNamespace, NVS_READONLY, &handle) != ESP_OK) {
    return String(fallback);
  }

  size_t length = 0;
  if (nvs_get_str(handle, key, nullptr, &length) != ESP_OK || length == 0) {
    nvs_close(handle);
    return String(fallback);
  }

  char *buffer = static_cast<char *>(malloc(length));
  if (buffer == nullptr) {
    nvs_close(handle);
    return String(fallback);
  }
  if (nvs_get_str(handle, key, buffer, &length) != ESP_OK) {
    free(buffer);
    nvs_close(handle);
    return String(fallback);
  }
  String value(buffer);
  free(buffer);
  nvs_close(handle);
  return value;
}

void nvsPutString(const char *key, const String &value) {
  nvs_handle_t handle;
  if (nvs_open(kPrefsNamespace, NVS_READWRITE, &handle) != ESP_OK) {
    return;
  }
  nvs_set_str(handle, key, value.c_str());
  nvs_commit(handle);
  nvs_close(handle);
}

void saveShardSnapshot() {
  nvsPutString(kPrefsTaskKey, shardTask);
  nvsPutString(kPrefsDeadlineKey, shardDeadline);
  nvsPutString(kPrefsPriorityKey, shardPriority);
  nvsPutString(kPrefsLanguageKey, shardLanguage);
}

bool parseTpodShardMessage(const std::string &value) {
  if (value.compare(0, strlen(kTpodShardPrefix), kTpodShardPrefix) != 0) {
    return false;
  }

  const bool wasScreenActive = shardScreenActive;
  const int oldTaskCount = taskLineCount();
  const String previousState = shardState;
  const String previousStatus = shardStatus;
  const String previousTask = shardTask;
  const String previousLanguage = shardLanguage;
  const bool previousPopupActive = popupActive;
  String payload = String(value.c_str());
  const int start = strlen(kTpodShardPrefix);
  const int p1 = payload.indexOf('|', start);
  const int p2 = p1 >= 0 ? payload.indexOf('|', p1 + 1) : -1;
  const int p3 = p2 >= 0 ? payload.indexOf('|', p2 + 1) : -1;
  const int p4 = p3 >= 0 ? payload.indexOf('|', p3 + 1) : -1;
  if (p1 < 0 || p2 < 0 || p3 < 0 || p4 < 0) {
    return true;
  }

  shardState = payload.substring(start, p1);
  applyLanguageFromState();
  shardPriority = payload.substring(p1 + 1, p2);
  shardDeadline = payload.substring(p2 + 1, p3);
  shardStatus = payload.substring(p3 + 1, p4);
  shardTask = payload.substring(p4 + 1);
  if (shardEnglishMode()) {
    shardDeadline.toUpperCase();
    shardStatus.toUpperCase();
    shardTask.toUpperCase();
  }
  if (shardTask.length() == 0) {
    shardTask = defaultTaskText();
  }
  const bool statusClearedTask = shardStatus.indexOf("CLEARED") >= 0;
  if (shardStatus.indexOf("ADDED") >= 0 ||
      statusClearedTask ||
      shardStatus.indexOf("READY") >= 0) {
    popupActive = false;
    popupText = "";
    popupRenderedProgress = -1;
  }
  if (statusClearedTask) {
    shardStatus = ">READY";
  }
  if (clearModeActive && !clearModeStatusActive()) {
    disarmClearModeState(false);
  }
  inferShardStateFromStatus();
  requestFullRedrawForSendTransition(previousState);
  clampSelectedTask();
  shardScreenActive = true;
  const int newTaskCount = taskLineCount();
  if (!clearModeActive && !popupActive && newTaskCount > oldTaskCount && newTaskCount <= kTaskMaxVisible) {
#if TPOD_TASK_ADD_ANIM
    startTaskAddAnimation(0);
#else
    stopTaskAddAnimation(false);
#endif
  } else if (newTaskCount <= oldTaskCount) {
    stopTaskAddAnimation(false);
  }
  if (!wasScreenActive) {
    shardRedrawRequested = true;
  } else {
    if (previousState != shardState || previousLanguage != shardLanguage) {
      shardFaceRedrawRequested = true;
    }
    if (previousStatus != shardStatus || consoleAnimBase.length() == 0) {
      startConsoleAnimation(true);
    }
    if (previousTask != shardTask || previousPopupActive != popupActive ||
        previousLanguage != shardLanguage || taskAddAnimActive) {
      shardTaskRedrawRequested = true;
    }
  }
  // Background snapshots with identical content must not postpone display
  // sleep. A new task or visible non-maintenance status transition still wakes TPOD.
  if (previousTask != shardTask ||
      (previousStatus != shardStatus &&
       (!displayOutputBlanked || statusShouldWakeDisplay(shardStatus)))) {
    requestDisplayWake();
  }
  saveShardSnapshot();
  return true;
}

bool parseTpodPopupMessage(const std::string &value) {
  if (value.compare(0, strlen(kTpodPopupPrefix), kTpodPopupPrefix) != 0) {
    return false;
  }

  String payload = String(value.c_str());
  const int start = strlen(kTpodPopupPrefix);
  const int p1 = payload.indexOf('|', start);
  if (p1 < 0) {
    return true;
  }

  const unsigned long duration = static_cast<unsigned long>(payload.substring(start, p1).toInt());
  if (duration == 0) {
    const bool wasScreenActive = shardScreenActive;
    popupActive = false;
    popupText = "";
    popupRenderedProgress = -1;
    updateShardStatus(">READY");
    if (!wasScreenActive) {
      shardRedrawRequested = true;
    } else {
      shardTaskRedrawRequested = true;
    }
    return true;
  }

  popupText = payload.substring(p1 + 1);
  popupText.replace("\r", " ");
  popupText.replace("\n", " ");
  popupText.trim();
  if (shardEnglishMode()) {
    popupText.toUpperCase();
  }
  if (popupText.length() == 0) {
    return true;
  }
  String popupStatus = popupText;
  popupStatus.toUpperCase();
  if (popupStatus.indexOf("CLEARED") >= 0) {
    const bool wasScreenActive = shardScreenActive;
    popupActive = false;
    popupText = "";
    popupRenderedProgress = -1;
    clearModeActive = false;
    clearModeReleaseRequired = false;
    shardScreenActive = true;
    updateShardStatus(">READY");
    if (!wasScreenActive) {
      shardRedrawRequested = true;
    } else {
      shardFaceRedrawRequested = true;
      shardTaskRedrawRequested = true;
    }
    return true;
  }
  popupActive = true;
  popupStartedAt = millis();
  popupDurationMs = duration;
  popupRenderedProgress = -1;
  nextPopupProgressAt = 0;
  clearModeActive = false;
  clearModeReleaseRequired = false;
  const bool wasScreenActive = shardScreenActive;
  shardScreenActive = true;
  if (popupStatus.indexOf("SEARCH") >= 0) {
    shardStatus = ">SEARCH SENT";
  } else {
    shardStatus = ">CONFIRM";
  }
  shardState = "talk";
  startConsoleAnimation(true);
  if (!wasScreenActive) {
    shardRedrawRequested = true;
  } else {
    shardFaceRedrawRequested = true;
    shardTaskRedrawRequested = true;
  }
  return true;
}

void loadShardSnapshot() {
  shardLanguage = nvsGetString(kPrefsLanguageKey, "ja");
  if (shardLanguage != "en" && shardLanguage != "ja") {
    shardLanguage = "ja";
  }
  shardTask = nvsGetString(kPrefsTaskKey, defaultTaskText());
  shardDeadline = nvsGetString(kPrefsDeadlineKey, "");
  shardPriority = nvsGetString(kPrefsPriorityKey, "");

  if (shardTask.length() == 0) {
    shardTask = defaultTaskText();
  }
  shardState = "idle";
  shardStatus = ">READY";
  clearModeActive = false;
  clearModeReleaseRequired = false;
  clampSelectedTask();
  shardScreenActive = true;
  shardRedrawRequested = true;
  requestDisplayWake();
}

void queueShardMessageFromBle(const std::string &value) {
  if (value.compare(0, strlen(kTpodShardPrefix), kTpodShardPrefix) != 0 &&
      value.compare(0, strlen(kTpodPopupPrefix), kTpodPopupPrefix) != 0 &&
      value.compare(0, strlen(kTpodLanguagePrefix), kTpodLanguagePrefix) != 0) {
    return;
  }

  const size_t copyLen = min(value.length(), kMaxShardMessageBytes);
  portENTER_CRITICAL(&pendingShardMux);
  if (pendingShardCount >= kPendingShardQueueDepth) {
    pendingShardTail = (pendingShardTail + 1) % kPendingShardQueueDepth;
    --pendingShardCount;
  }
  char *slot = pendingShardMessages[pendingShardHead];
  memcpy(slot, value.data(), copyLen);
  slot[copyLen] = '\0';
  pendingShardHead = (pendingShardHead + 1) % kPendingShardQueueDepth;
  ++pendingShardCount;
  portEXIT_CRITICAL(&pendingShardMux);
}

bool popPendingShardMessage(char *local, size_t localLen) {
  if (local == nullptr || localLen == 0 || pendingShardCount == 0) {
    return false;
  }
  portENTER_CRITICAL(&pendingShardMux);
  if (pendingShardCount > 0) {
    strncpy(local, pendingShardMessages[pendingShardTail], localLen - 1);
    local[localLen - 1] = '\0';
    pendingShardTail = (pendingShardTail + 1) % kPendingShardQueueDepth;
    --pendingShardCount;
  }
  portEXIT_CRITICAL(&pendingShardMux);
  return local[0] != '\0';
}

void handlePendingShardMessage() {
  char local[kMaxShardMessageBytes + 1] = {};
  while (popPendingShardMessage(local, sizeof(local))) {
    const std::string message(local);
    if (!parseTpodLanguageMessage(message) && !parseTpodPopupMessage(message)) {
      parseTpodShardMessage(message);
    }
    local[0] = '\0';
  }
}

void drawShardIfRequested() {
  if (!displayCanDraw()) {
    return;
  }
  if (shardRedrawRequested && !recording && !sending) {
    drawTpodScreen();
    return;
  }
  if (shardFaceRedrawRequested && !recording) {
    drawDotFace(true);
    shardFaceRedrawRequested = false;
  }
  if (shardConsoleRedrawRequested && !recording) {
    drawConsoleStatusOnly(false);
  }
  if (shardTaskRedrawRequested && !recording && !sending) {
    drawTpodLowerArea();
  }
}

void updatePopupProgressIfNeeded() {
  if (!popupActive || recording || sending) {
    return;
  }
  const unsigned long now = millis();
  if (now - popupStartedAt >= popupDurationMs) {
    popupActive = false;
    popupText = "";
    popupRenderedProgress = -1;
    updateShardStatus(">READY");
    shardTaskRedrawRequested = true;
    drawShardIfRequested();
    return;
  }
  if (displayCanDraw() && now >= nextPopupProgressAt) {
    drawPopupProgress(false);
  }
}

void haltWithError(const char *label, esp_err_t err) {
  Serial.printf("ERROR %s: %s (%d)\n", label, esp_err_to_name(err), static_cast<int>(err));
  drawStatus("ERROR", label);
  while (true) {
    delay(1000);
  }
}

void setupDisplay(bool showBootStatus) {
  ledcSetup(kBacklightPwmChannel, kBacklightPwmHz, kBacklightPwmBits);
  backlightPwmAttached = false;
  forceBacklightOff();
  delay(kDisplayInitDelayMs);
  hardResetDisplayPanel();
  tft.init();
  restoreDisplayControllerState();
  tft.fillScreen(TFT_BLACK);
  resetDisplayRenderState();
  displayOutputBlanked = true;
  lastDisplayActivityAt = millis();
  setupTextSprites();
  if (showBootStatus) {
    drawStatus(localizedText("起動中", "BOOTING"), "ADPCM BLE MIC");
    displayOutputBlanked = false;
    setBacklightDuty(TFT_BACKLIGHT_ACTIVE_DUTY);
  }
}

void setupButtons() {
  pinMode(BUTTON_PREV_PIN, INPUT_PULLUP);
  pinMode(BUTTON_NEXT_PIN, INPUT_PULLUP);
  pinMode(BUTTON_CLEAR_PIN, INPUT_PULLUP);
}

bool anyButtonHeld() {
  return digitalRead(BUTTON_PREV_PIN) == LOW ||
         digitalRead(BUTTON_NEXT_PIN) == LOW ||
         digitalRead(BUTTON_CLEAR_PIN) == LOW;
}

bool button1Held() {
  return digitalRead(BUTTON_PREV_PIN) == LOW;
}

bool button2Held() {
  return digitalRead(BUTTON_NEXT_PIN) == LOW;
}

bool button3Held() {
  return digitalRead(BUTTON_CLEAR_PIN) == LOW;
}

bool actionButtonHeld(bool b1, bool b2, bool b3) {
  return b1 || b2 || b3;
}

bool actionButtonHeld() {
  return actionButtonHeld(button1Held(), button2Held(), button3Held());
}

bool powerButtonHeld() {
  if (!pm1Ready) {
    return false;
  }
  bool pressed = false;
  return pm1.btnGetState(&pressed) == M5PM1_OK && pressed;
}

void setupPdmMic() {
  i2s_config_t config = {};
  config.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_RX | I2S_MODE_PDM);
  config.sample_rate = PDM_SAMPLE_RATE;
  config.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  config.channel_format = I2S_CHANNEL_FMT_ONLY_LEFT;
  config.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  config.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
  config.dma_buf_count = 4;
  config.dma_buf_len = kPdmReadSamples;
  config.use_apll = false;
  config.tx_desc_auto_clear = false;
  config.fixed_mclk = 0;
  config.mclk_multiple = I2S_MCLK_MULTIPLE_256;
  config.bits_per_chan = I2S_BITS_PER_CHAN_16BIT;

  esp_err_t err = i2s_driver_install(kI2sPort, &config, 0, nullptr);
  if (err != ESP_OK) {
    haltWithError("i2s_driver_install", err);
  }

  i2s_pin_config_t pins = {};
  pins.bck_io_num = I2S_PIN_NO_CHANGE;
  pins.ws_io_num = PDM_CLK_PIN;
  pins.data_out_num = I2S_PIN_NO_CHANGE;
  pins.data_in_num = PDM_DATA_PIN;
  err = i2s_set_pin(kI2sPort, &pins);
  if (err != ESP_OK) {
    haltWithError("i2s_set_pin", err);
  }

  err = i2s_set_pdm_rx_down_sample(kI2sPort, I2S_PDM_DSR_16S);
  if (err != ESP_OK) {
    haltWithError("i2s_set_pdm_rx_down_sample", err);
  }
  i2s_zero_dma_buffer(kI2sPort);
  err = i2s_stop(kI2sPort);
  if (err != ESP_OK) {
    haltWithError("i2s_stop", err);
  }
  pdmClockRunning = false;
}

bool startPdmClock() {
  if (pdmClockRunning) {
    return true;
  }
  const esp_err_t err = i2s_start(kI2sPort);
  if (err != ESP_OK) {
    Serial.printf("PDM clock start failed: %s (%d)\n", esp_err_to_name(err), static_cast<int>(err));
    return false;
  }
  pdmClockRunning = true;
  return true;
}

void stopPdmClock() {
  if (!pdmClockRunning) {
    return;
  }
  const esp_err_t err = i2s_stop(kI2sPort);
  if (err != ESP_OK) {
    Serial.printf("PDM clock stop failed: %s (%d)\n", esp_err_to_name(err), static_cast<int>(err));
    return;
  }
  pdmClockRunning = false;
}

void setupPacketStore() {
#ifdef BOARD_HAS_PSRAM
  if (!psramFound()) {
    psramInit();
  }
  Serial.printf("PSRAM: found=%s size=%u free=%u\n",
                psramFound() ? "yes" : "no",
                static_cast<unsigned>(ESP.getPsramSize()),
                static_cast<unsigned>(ESP.getFreePsram()));
#endif
  packetStore = static_cast<uint8_t *>(heap_caps_malloc(kPacketStoreBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  if (packetStore == nullptr) {
    packetStore = static_cast<uint8_t *>(malloc(kPacketStoreBytes));
  }
  pcmStore = static_cast<int16_t *>(heap_caps_malloc(kPcmStoreBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  if (pcmStore == nullptr) {
    pcmStore = static_cast<int16_t *>(malloc(kPcmStoreBytes));
  }
  if (packetStore == nullptr || pcmStore == nullptr) {
    drawStatus("ERROR", localizedText("録音バッファ不足", "RECORDING BUFFER FULL"));
    while (true) {
      delay(1000);
    }
  }
  Serial.printf("Audio buffers: ADPCM=%u bytes, PCM=%u bytes, max packets=%u\n",
                static_cast<unsigned>(kPacketStoreBytes),
                static_cast<unsigned>(kPcmStoreBytes),
                static_cast<unsigned>(kMaxDataPackets));
}

uint8_t encodeImaNibble(int16_t sample, AdpcmState &state) {
  int step = kStepTable[state.index];
  int diff = static_cast<int>(sample) - state.predictor;
  uint8_t code = 0;
  if (diff < 0) {
    code = 8;
    diff = -diff;
  }

  int delta = step >> 3;
  if (diff >= step) {
    code |= 4;
    diff -= step;
    delta += step;
  }
  if (diff >= (step >> 1)) {
    code |= 2;
    diff -= step >> 1;
    delta += step >> 1;
  }
  if (diff >= (step >> 2)) {
    code |= 1;
    delta += step >> 2;
  }

  if (code & 8) {
    state.predictor -= delta;
  } else {
    state.predictor += delta;
  }
  state.predictor = constrain(state.predictor, -32768, 32767);
  state.index += kIndexTable[code & 0x0f];
  state.index = constrain(state.index, 0, 88);
  return code & 0x0f;
}

size_t encodeAdpcm(const int16_t *samples, size_t count, uint8_t *out, AdpcmState &state) {
  size_t outIndex = 0;
  for (size_t i = 0; i < count; ++i) {
    const uint8_t nibble = encodeImaNibble(samples[i], state);
    if ((i & 1) == 0) {
      out[outIndex] = nibble << 4;
    } else {
      out[outIndex++] |= nibble;
    }
  }
  if ((count & 1) != 0) {
    ++outIndex;
  }
  return outIndex;
}

void writeLe16(uint8_t *dst, uint16_t value) {
  dst[0] = static_cast<uint8_t>(value & 0xff);
  dst[1] = static_cast<uint8_t>((value >> 8) & 0xff);
}

void writeLe32(uint8_t *dst, uint32_t value) {
  dst[0] = static_cast<uint8_t>(value & 0xff);
  dst[1] = static_cast<uint8_t>((value >> 8) & 0xff);
  dst[2] = static_cast<uint8_t>((value >> 16) & 0xff);
  dst[3] = static_cast<uint8_t>((value >> 24) & 0xff);
}

size_t writeCommonHeader(uint8_t *dst,
                         uint8_t type,
                         uint16_t seq,
                         uint16_t sampleCount,
                         int16_t predictor,
                         uint8_t index,
                         uint16_t gainQ8,
                         uint8_t payloadLen) {
  dst[0] = 'A';
  dst[1] = 'D';
  dst[2] = 'P';
  dst[3] = '1';
  dst[4] = type;
  dst[5] = kPacketVersion;
  writeLe16(dst + 6, seq);
  writeLe16(dst + 8, sampleCount);
  writeLe16(dst + 10, static_cast<uint16_t>(predictor));
  dst[12] = index;
  writeLe16(dst + 13, gainQ8);
  dst[15] = payloadLen;
  return kPacketHeaderBytes;
}

void resetRecordingState() {
  dataPacketCount = 0;
  recordedSamples = 0;
  preEmphasisPrev = 0.0f;
  adpcmState = {};
}

uint16_t readLe16(const uint8_t *src) {
  return static_cast<uint16_t>(src[0]) | (static_cast<uint16_t>(src[1]) << 8);
}

size_t samplesPerPacketForMtu(uint16_t mtu) {
  if (mtu < kMinBleMtuBytes) {
    mtu = kMinBleMtuBytes;
  }
  if (mtu > kBleMtuBytes) {
    mtu = kBleMtuBytes;
  }

  const size_t mtuPayloadBytes = mtu - 3;
  const size_t attPayloadBytes = mtuPayloadBytes < kMaxBlePacketBytes ?
                                 mtuPayloadBytes : kMaxBlePacketBytes;
  if (attPayloadBytes <= kPacketHeaderBytes) {
    return kMinSamplesPerPacket;
  }
  const size_t payloadBytes = attPayloadBytes - kPacketHeaderBytes;
  size_t samples = payloadBytes * 2;
  if (samples < kMinSamplesPerPacket) {
    samples = kMinSamplesPerPacket;
  }
  if (samples > kMaxSamplesPerPacket) {
    samples = kMaxSamplesPerPacket;
  }
  return samples;
}

size_t storedDataPacketBytes(const uint8_t *packet) {
  const uint16_t sampleCount = readLe16(packet + 8);
  return kPacketHeaderBytes + ((sampleCount + 1) / 2);
}

uint32_t pendingRecordingChecksum(const uint8_t *data, size_t length) {
  uint32_t hash = 2166136261UL;
  for (size_t i = 0; i < length; ++i) {
    hash ^= data[i];
    hash *= 16777619UL;
  }
  return hash;
}

bool clearPersistedPendingRecording() {
  if (!pendingRecordingStorageReady || !SPIFFS.exists(kPendingRecordingPath)) {
    pendingRecordingPersisted = false;
    return true;
  }
  const bool removed = SPIFFS.remove(kPendingRecordingPath);
  if (removed) {
    pendingRecordingPersisted = false;
  } else {
    Serial.println("Pending audio remove failed");
  }
  return removed;
}

bool persistPendingRecording() {
  if (!pendingRecordingStorageReady || packetStore == nullptr || dataPacketCount == 0) {
    return false;
  }

  const size_t payloadBytes = dataPacketCount * kPacketBytes;
  if (payloadBytes > kPacketStoreBytes) {
    Serial.println("Pending audio exceeds storage buffer");
    return false;
  }

  PendingRecordingHeader header;
  header.headerBytes = sizeof(header);
  header.recordingId = recordingId;
  header.encodedBlockSamples = encodedBlockSamples;
  header.recordedSamples = recordedSamples;
  header.recordedDurationMs = millis() - recordingStartedAt;
  header.payloadBytes = payloadBytes;
  header.checksum = pendingRecordingChecksum(packetStore, payloadBytes);

  SPIFFS.remove(kPendingRecordingTempPath);
  File file = SPIFFS.open(kPendingRecordingTempPath, FILE_WRITE);
  if (!file) {
    Serial.println("Pending audio temp open failed");
    return false;
  }
  const bool written = file.write(reinterpret_cast<const uint8_t *>(&header), sizeof(header)) == sizeof(header) &&
                       file.write(packetStore, payloadBytes) == payloadBytes;
  file.flush();
  file.close();
  if (!written) {
    SPIFFS.remove(kPendingRecordingTempPath);
    Serial.println("Pending audio write failed");
    return false;
  }

  SPIFFS.remove(kPendingRecordingPath);
  if (!SPIFFS.rename(kPendingRecordingTempPath, kPendingRecordingPath)) {
    SPIFFS.remove(kPendingRecordingTempPath);
    Serial.println("Pending audio commit failed");
    return false;
  }
  pendingRecordingPersisted = true;
  Serial.printf("Pending audio saved: %u bytes\n", static_cast<unsigned>(payloadBytes));
  return true;
}

void queuePendingRecording() {
  pendingRecording = true;
  pendingRecordingPersisted = persistPendingRecording();
  if (!bleClientConnected) {
    applyBleActivePower();
    startBleAdvertising(true);
  }
  shardScreenActive = true;
  updateShardStatus(">WAIT PHONE");
  drawShardIfRequested();
  Serial.printf("Recording queued until phone reconnects: persisted=%d\n",
                pendingRecordingPersisted ? 1 : 0);
}

void loadPersistedPendingRecording() {
  if (!pendingRecordingStorageReady || !SPIFFS.exists(kPendingRecordingPath) || packetStore == nullptr) {
    return;
  }

  File file = SPIFFS.open(kPendingRecordingPath, FILE_READ);
  PendingRecordingHeader header;
  const bool headerRead = file && file.read(reinterpret_cast<uint8_t *>(&header), sizeof(header)) == sizeof(header);
  const bool validHeader = headerRead && header.magic == kPendingRecordingMagic &&
                           header.version == kPendingRecordingVersion &&
                           header.headerBytes == sizeof(header) &&
                           header.payloadBytes > 0 &&
                           header.payloadBytes <= kPacketStoreBytes &&
                           header.payloadBytes % kPacketBytes == 0 &&
                           header.recordedSamples > 0 && header.recordedSamples <= kMaxPcmSamples;
  if (!validHeader || file.size() != sizeof(header) + header.payloadBytes) {
    if (file) {
      file.close();
    }
    SPIFFS.remove(kPendingRecordingPath);
    Serial.println("Discarded invalid pending audio");
    return;
  }

  const size_t readBytes = file.read(packetStore, header.payloadBytes);
  file.close();
  if (readBytes != header.payloadBytes ||
      pendingRecordingChecksum(packetStore, header.payloadBytes) != header.checksum) {
    SPIFFS.remove(kPendingRecordingPath);
    Serial.println("Discarded corrupt pending audio");
    return;
  }

  dataPacketCount = header.payloadBytes / kPacketBytes;
  recordedSamples = header.recordedSamples;
  recordingId = header.recordingId;
  encodedBlockSamples = header.encodedBlockSamples;
  recordingStartedAt = millis() - header.recordedDurationMs;
  pendingRecording = true;
  pendingRecordingPersisted = true;
  pendingRecordingSendRequested = false;
  shardScreenActive = true;
  updateShardStatus(">WAIT PHONE");
  Serial.printf("Pending audio restored: packets=%u\n", static_cast<unsigned>(dataPacketCount));
}

void setupPendingRecordingStorage() {
  pendingRecordingStorageReady = SPIFFS.begin(true);
  if (!pendingRecordingStorageReady) {
    Serial.println("Pending audio storage unavailable");
    return;
  }
  loadPersistedPendingRecording();
}

void drawRecordingProgress() {
  const uint32_t samples = recordedSamples;
  const uint32_t maxSamples = static_cast<uint32_t>(PDM_SAMPLE_RATE) * kMaxRecordSeconds;
  const uint32_t clampedSamples = samples > maxSamples ? maxSamples : samples;
  const int progress = static_cast<int>(clampedSamples * 100 / maxSamples);
  const float seconds = static_cast<float>(samples) / PDM_SAMPLE_RATE;

  tft.setTextWrap(false, false);
  tft.setFont(&fonts::efontJA_12);
  tft.setTextSize(1);
  tft.setTextColor(dimGreen(), TFT_BLACK);
  tft.fillRect(42, 104, 156, 18, TFT_BLACK);
  tft.setCursor(42, 104);
  tft.printf("%.1fs / %us", seconds, kMaxRecordSeconds);
  drawProgressBar(progress);
}

bool appendEncodedBlock(const int16_t *samples, size_t count) {
  if (dataPacketCount >= kMaxDataPackets) {
    return false;
  }

  int64_t sum = 0;
  for (size_t i = 0; i < count; ++i) {
    sum += samples[i];
  }
  const float mean = count > 0 ? static_cast<float>(sum) / count : 0.0f;

  float pre[kMaxSamplesPerPacket];
  double squareSum = 0.0;
  for (size_t i = 0; i < count; ++i) {
    float x = static_cast<float>(samples[i]) - mean;
    if (fabsf(x) < kNoiseGateCounts) {
      x = 0.0f;
    }
    const float y = x - kPreEmphasisAlpha * preEmphasisPrev;
    preEmphasisPrev = x;
    pre[i] = y;
    squareSum += static_cast<double>(y) * y;
  }

  const float blockRms = count > 0 ? sqrtf(static_cast<float>(squareSum / count)) : 0.0f;
  float gain = kAdpcmMaxGain;
  if (blockRms > 1.0f) {
    gain = fminf(kAdpcmTargetRms / blockRms, kAdpcmMaxGain);
  }

  int16_t boosted[kMaxSamplesPerPacket];
  for (size_t i = 0; i < count; ++i) {
    const float value = fmaxf(-32768.0f, fminf(32767.0f, pre[i] * gain));
    boosted[i] = static_cast<int16_t>(lrintf(value));
  }

  uint8_t *packet = packetStore + dataPacketCount * kPacketBytes;
  const AdpcmState packetStartState = adpcmState;
  const uint16_t gainQ8 = static_cast<uint16_t>(fminf(65535.0f, gain * 256.0f + 0.5f));
  writeCommonHeader(packet,
                    kPacketTypeData,
                    static_cast<uint16_t>(dataPacketCount),
                    static_cast<uint16_t>(count),
                    static_cast<int16_t>(packetStartState.predictor),
                    static_cast<uint8_t>(packetStartState.index),
                    gainQ8,
                    0);
  const size_t payloadLen = encodeAdpcm(boosted, count, packet + kPacketHeaderBytes, adpcmState);
  packet[15] = payloadLen <= 255 ? static_cast<uint8_t>(payloadLen) : 0;
  ++dataPacketCount;
  return true;
}

void captureTask(void *) {
  while (true) {
    if (!recording) {
      captureBusy = false;
      vTaskDelay(kCaptureIdleDelayTicks);
      continue;
    }

    const uint32_t writeIndex = recordedSamples;
    if (writeIndex >= kMaxPcmSamples) {
      recordingFull = true;
      recording = false;
      continue;
    }

    const size_t remainingSamples = kMaxPcmSamples - writeIndex;
    const size_t requestedSamples = remainingSamples > kPdmReadSamples ? kPdmReadSamples : remainingSamples;
    captureBusy = true;
    size_t bytesRead = 0;
    const esp_err_t err = i2s_read(kI2sPort,
                                   pcmStore + writeIndex,
                                   requestedSamples * sizeof(int16_t),
                                   &bytesRead,
                                   pdMS_TO_TICKS(100));
    if (err == ESP_OK && bytesRead > 0) {
      const size_t count = bytesRead / sizeof(int16_t);
      recordedSamples += count;
      if (recordedSamples >= kMaxPcmSamples) {
        recordingFull = true;
        recording = false;
      }
    }
    captureBusy = false;
  }
}

bool encodeRecordingToPackets() {
  dataPacketCount = 0;
  preEmphasisPrev = 0.0f;
  adpcmState = {};

  if (bleServer != nullptr && activeConnHandle != 0) {
    const uint16_t negotiatedMtu = bleServer->getPeerMTU(activeConnHandle);
    if (negotiatedMtu >= kMinBleMtuBytes) {
      peerMtu = negotiatedMtu;
    }
  }
  encodedBlockSamples = static_cast<uint16_t>(samplesPerPacketForMtu(peerMtu));
  Serial.printf("Encoding with MTU=%u block_samples=%u\n",
                static_cast<unsigned>(peerMtu),
                static_cast<unsigned>(encodedBlockSamples));

  const uint32_t totalSamples = recordedSamples;
  size_t offset = 0;
  while (offset < totalSamples) {
    const size_t remaining = totalSamples - offset;
    const size_t count = remaining > encodedBlockSamples ? encodedBlockSamples : remaining;
    if (!appendEncodedBlock(pcmStore + offset, count)) {
      return false;
    }
    offset += count;
    if ((dataPacketCount % 16) == 0) {
      updateConsoleAnimationIfNeeded();
      delay(1);
    }
  }
  return true;
}

void setupCaptureTask() {
  const BaseType_t ok = xTaskCreatePinnedToCore(
      captureTask,
      "adpcm_capture",
      12288,
      nullptr,
      5,
      &captureTaskHandle,
      0);
  if (ok != pdPASS) {
    drawStatus("ERROR", localizedText("録音タスク作成失敗", "RECORD TASK FAILED"));
    while (true) {
      delay(1000);
    }
  }
}

void startRecording() {
  const bool hadPopup = popupActive;
  popupActive = false;
  popupText = "";
  clearModeActive = false;
  clearModeReleaseRequired = false;
  clearPersistedPendingRecording();
  resetRecordingState();
  pendingRecording = false;
  pendingRecordingSendRequested = false;
  ++recordingId;
  recordingFull = false;
  recordingStartedAt = millis();
  lastStatusAt = 0;
  lastRecordingUiAt = 0;
  if (!startPdmClock()) {
    updateShardStatus(">MIC ERROR");
    drawShardIfRequested();
    return;
  }
  i2s_zero_dma_buffer(kI2sPort);
  shardScreenActive = true;
  if (hadPopup) {
    shardTaskRedrawRequested = true;
  }
  updateShardStatus(">LISTENING");
  drawShardIfRequested();
  recording = true;
  Serial.println("ADPCM recording started");
}

bool indicatePacket(const uint8_t *data, size_t len) {
  if (txCharacteristic == nullptr || !bleClientConnected) {
    return false;
  }

  indicationDone = false;
  indicationFailed = false;
  txCharacteristic->notify(data, len, false);

  const unsigned long startedAt = millis();
  while (bleClientConnected && !indicationDone && !indicationFailed &&
         millis() - startedAt < kIndicationTimeoutMs) {
    pumpTransferUi();
    delay(1);
  }

  if (kIndicationGapMs > 0) {
    delay(kIndicationGapMs);
  }
  return indicationDone && !indicationFailed;
}

bool indicateText(const String &text) {
  if (txCharacteristic == nullptr || !bleClientConnected || text.length() == 0) {
    return false;
  }
  indicationDone = false;
  indicationFailed = false;
  txCharacteristic->notify(reinterpret_cast<const uint8_t *>(text.c_str()), text.length(), false);

  const unsigned long startedAt = millis();
  while (bleClientConnected && !indicationDone && !indicationFailed &&
         millis() - startedAt < kIndicationTimeoutMs) {
    pumpTransferUi();
    delay(1);
  }
  return indicationDone && !indicationFailed;
}

void notifyTextNoWait(const String &text) {
  if (txCharacteristic == nullptr || !bleClientConnected || text.length() == 0) {
    return;
  }
  txCharacteristic->notify(reinterpret_cast<const uint8_t *>(text.c_str()), text.length(), false);
}

void logPm1Result(const char *action, m5pm1_err_t err) {
  if (err != M5PM1_OK) {
    Serial.printf("PM1 %s failed: %d\n", action, static_cast<int>(err));
  }
}

void applyChargeCurrentLimit() {
  if (!pm1Ready || !kChargeLimitLowCurrent) {
    return;
  }
  const m5pm1_err_t err = pm1.gpioSet(M5PM1_GPIO_NUM_3,
                                      M5PM1_GPIO_MODE_INPUT,
                                      0,
                                      M5PM1_GPIO_PULL_NONE,
                                      M5PM1_GPIO_DRIVE_PUSHPULL);
  logPm1Result("charge current low", err);
  if (err == M5PM1_OK) {
    Serial.println("PM1 charge current set to low-current CHG_PROG mode");
  }
}

void applyChargePolicy(bool force) {
  if (!pm1Ready) {
    return;
  }
  if (!force && (chargeEnablePending || chargeEnabledApplied)) {
    return;
  }

  applyChargeCurrentLimit();
  if (!kBatteryChargeEnable) {
    const m5pm1_err_t err = pm1.setChargeEnable(false);
    logPm1Result("charge disable", err);
    chargeEnablePending = false;
    chargeEnabledApplied = false;
    chargeEnableAt = 0;
    return;
  }

  const m5pm1_err_t err = pm1.setChargeEnable(false);
  logPm1Result("charge pre-delay disable", err);
  chargeEnabledApplied = false;
  chargeEnablePending = true;
  chargeEnableAt = millis() + kChargeEnableDelayMs;
  Serial.printf("PM1 charge enable delayed by %lums\n", kChargeEnableDelayMs);
}

void updateChargePolicy() {
  if (!pm1Ready || !chargeEnablePending ||
      static_cast<long>(millis() - chargeEnableAt) < 0) {
    return;
  }

  applyChargeCurrentLimit();
  const m5pm1_err_t err = pm1.setChargeEnable(true);
  logPm1Result("charge enable", err);
  chargeEnablePending = false;
  chargeEnabledApplied = err == M5PM1_OK;
  if (err == M5PM1_OK) {
    Serial.println("PM1 charge enabled after startup delay");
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
  applyChargePolicy(true);
  logPm1Result("double-off disable", pm1.setDoubleOffDisable(true));
  logPm1Result("button irq clear", pm1.irqClearBtnAll());
  logPm1Result("system irq clear", pm1.irqClearSysAll());
  logPm1Result("gpio irq clear", pm1.irqClearGpioAll());
  Serial.println("PM1 power monitor ready, charge policy applied, double-off disabled");
}

String powerSourceLabel(m5pm1_pwr_src_t src) {
  switch (src) {
    case M5PM1_PWR_SRC_5VIN:
      return "usb";
    case M5PM1_PWR_SRC_5VINOUT:
      return "5vinout";
    case M5PM1_PWR_SRC_BAT:
      return "bat";
    default:
      return "unknown";
  }
}

String batteryModeLabel(uint16_t vbatMv, uint16_t vinMv, uint16_t fiveVoltMv, m5pm1_pwr_src_t src) {
  const bool externalPower = src == M5PM1_PWR_SRC_5VIN ||
                             src == M5PM1_PWR_SRC_5VINOUT ||
                             vinMv >= 4300 ||
                             fiveVoltMv >= 4300;
  if (!externalPower) {
    return "battery";
  }
  if (vbatMv == 0) {
    return "usb";
  }
  if (!kBatteryChargeEnable) {
    return "charge_off";
  }
  if (vbatMv >= 4150) {
    return "full";
  }
  return "charging";
}

bool refreshBatteryStatusIfNeeded(bool force) {
  if (!pm1Ready) {
    return false;
  }
  const unsigned long now = millis();
  const unsigned long sampleInterval =
      batteryStatus.externalPower ? kBatteryChargingSampleIntervalMs : kBatterySampleIntervalMs;
  if (!force && now - lastBatterySampleAt < sampleInterval) {
    return false;
  }
  lastBatterySampleAt = now;

  BatteryStatus next;
  m5pm1_pwr_src_t source = M5PM1_PWR_SRC_UNKNOWN;
  const m5pm1_err_t vbatErr = pm1.readVbat(&next.vbatMv);
  const m5pm1_err_t vinErr = pm1.readVin(&next.vinMv);
  const m5pm1_err_t fiveVoltErr = pm1.read5VInOut(&next.fiveVoltMv);
  const m5pm1_err_t sourceErr = pm1.getPowerSource(&source);
  next.valid = vbatErr == M5PM1_OK;
  next.source = sourceErr == M5PM1_OK ? powerSourceLabel(source) : "unknown";
  next.mode = batteryModeLabel(next.vbatMv, next.vinMv, next.fiveVoltMv, source);
  next.externalPower = source == M5PM1_PWR_SRC_5VIN ||
                       source == M5PM1_PWR_SRC_5VINOUT ||
                       next.vinMv >= 4300 || next.fiveVoltMv >= 4300;
  if (vinErr != M5PM1_OK && fiveVoltErr != M5PM1_OK && sourceErr != M5PM1_OK) {
    next.externalPower = false;
  }
  if (next.externalPower) {
    lastExternalPowerSeenAt = now;
  }
  if (batteryStatus.externalPower != next.externalPower) {
    lastExternalPowerChangedAt = now;
    Serial.printf("External power %s: src=%s mode=%s vbat=%umV vin=%umV 5v=%umV\n",
                  next.externalPower ? "connected" : "removed",
                  next.source.c_str(),
                  next.mode.c_str(),
                  next.vbatMv,
                  next.vinMv,
                  next.fiveVoltMv);
    if (next.externalPower) {
      applyChargePolicy(true);
    }
  }

  const bool changed = batteryStatus.valid != next.valid ||
                       batteryStatus.externalPower != next.externalPower ||
                       batteryStatus.vbatMv != next.vbatMv ||
                       batteryStatus.source != next.source ||
                       batteryStatus.mode != next.mode;
  batteryStatus = next;
  if (changed) {
    batteryIndicatorRedrawRequested = true;
  }
  return true;
}

void updateBatteryIndicatorIfNeeded() {
  refreshBatteryStatusIfNeeded();
  if (batteryIndicatorRedrawRequested && shardScreenActive && displayCanDraw() &&
      !recording && !sending) {
    drawChargingIndicator();
  }
}

void updateBatteryTelemetryIfNeeded() {
  if (!pm1Ready || !bleClientConnected || recording || sending) {
    return;
  }
  const unsigned long now = millis();
  refreshBatteryStatusIfNeeded();
  const unsigned long telemetryInterval =
      batteryStatus.externalPower ? kBatteryChargingTelemetryIntervalMs : kBatteryTelemetryIntervalMs;
  if (now - lastBatteryTelemetryAt < telemetryInterval) {
    return;
  }
  lastBatteryTelemetryAt = now;
  if (!batteryStatus.valid) {
    return;
  }
  const int bodyPct = batteryPercentFromMv(batteryStatus.vbatMv);
  String payload = "BAT|vbat=" + String(batteryStatus.vbatMv) +
                   "|pct=" + String(bodyPct) +
                   "|body_pct=" + String(bodyPct) +
                   "|tpod_pct=" + String(bodyPct) +
                   "|pct_src=tpod_voltage" +
                   "|vin=" + String(batteryStatus.vinMv) +
                   "|5v=" + String(batteryStatus.fiveVoltMv) +
                   "|src=" + batteryStatus.source +
                   "|mode=" + batteryStatus.mode;
  if (batteryStatus.externalPower) {
    payload += "|pct_note=charging_estimate";
  }
  if (syncedBatteryPercentValid()) {
    payload += "|phone_pct=" + String(syncedBatteryPercent);
  }
  notifyTextNoWait(payload);
}

void sendControlPacket(uint8_t type) {
  uint8_t packet[kPacketHeaderBytes + 12] = {};
  writeCommonHeader(packet,
                    type,
                    recordingId,
                    PDM_SAMPLE_RATE,
                    0,
                    0,
                    0,
                    12);
  writeLe32(packet + kPacketHeaderBytes, recordedSamples);
  writeLe16(packet + kPacketHeaderBytes + 4, static_cast<uint16_t>(dataPacketCount));
  writeLe16(packet + kPacketHeaderBytes + 6, encodedBlockSamples);
  writeLe32(packet + kPacketHeaderBytes + 8, millis() - recordingStartedAt);
  indicatePacket(packet, sizeof(packet));
}

void sendRecording() {
  if (dataPacketCount == 0) {
    shardScreenActive = true;
    updateShardStatus(">READY");
    return;
  }
  if (!bleClientConnected) {
    queuePendingRecording();
    return;
  }

  pendingRecordingSendRequested = false;
  shardScreenActive = true;
  updateShardStatus(">SENDING");
  drawShardIfRequested();
  applyBleActivePower();
  applyBleActiveConnectionParams();
  sending = true;
  drawDotFace(true);
  const unsigned long sendingStartedAt = millis();
  pumpTransferUiFor(30);
  Serial.printf("Sending ADPCM: packets=%u samples=%u\n",
                static_cast<unsigned>(dataPacketCount),
                static_cast<unsigned>(recordedSamples));
  sendControlPacket(kPacketTypeStart);
  bool sentAll = true;

  for (size_t i = 0; i < dataPacketCount && bleClientConnected; ++i) {
    const uint8_t *packet = packetStore + i * kPacketBytes;
    if (!indicatePacket(packet, storedDataPacketBytes(packet))) {
      sentAll = false;
      Serial.printf("Indication failed at packet %u\n", static_cast<unsigned>(i));
      updateShardStatus(">SEND ERROR");
      drawShardIfRequested();
      break;
    }
  }

  if (!bleClientConnected) {
    sentAll = false;
  }
  if (bleClientConnected) {
    sendControlPacket(kPacketTypeEnd);
  }
  while (sentAll && bleClientConnected && millis() - sendingStartedAt < kSendingAnimationMinMs) {
    pumpTransferUi();
    delay(5);
  }
  sending = false;
  if (bleClientConnected) {
    applyBleIdleConnectionParams();
    applyBleIdlePower();
  }

  if (sentAll && bleClientConnected) {
    pendingRecording = false;
    clearPersistedPendingRecording();
    shardScreenActive = true;
    updateShardStatus(">DETECTED TASK");
    drawShardIfRequested();
  } else {
    queuePendingRecording();
  }
}

void stopRecordingAndSend() {
  recording = false;
  recordingFull = false;
  const unsigned long waitStartedAt = millis();
  while (captureBusy && millis() - waitStartedAt < 350) {
    delay(1);
  }
  stopPdmClock();
  const float seconds = static_cast<float>(recordedSamples) / PDM_SAMPLE_RATE;
  Serial.printf("PCM recording stopped: %.2fs samples=%u\n",
                seconds,
                static_cast<unsigned>(recordedSamples));
  shardScreenActive = true;
  updateShardStatus(">ENCODING");
  drawShardIfRequested();
  if (!encodeRecordingToPackets()) {
    updateShardStatus(">ENCODE ERROR");
    drawShardIfRequested();
    delay(900);
    shardScreenActive = true;
    updateShardStatus(">READY");
    drawShardIfRequested();
    return;
  }
  Serial.printf("ADPCM encoded packets=%u\n", static_cast<unsigned>(dataPacketCount));
  sendRecording();
}

void discardShortRecording() {
  recording = false;
  recordingFull = false;
  const unsigned long waitStartedAt = millis();
  while (captureBusy && millis() - waitStartedAt < 120) {
    delay(1);
  }
  stopPdmClock();
  resetRecordingState();
  if (shardScreenActive) {
    updateShardStatus(">READY");
    shardTaskRedrawRequested = true;
  } else {
    shardScreenActive = true;
    updateShardStatus(">READY");
  }
}

unsigned long parseDebugDurationMs(const String &args) {
  const long requestedMs = args.toInt();
  if (requestedMs <= 0) {
    return kSerialDebugSendTestMs;
  }
  if (requestedMs < 250) {
    return 250;
  }
  if (requestedMs > static_cast<long>(kSerialDebugSendTestMaxMs)) {
    return kSerialDebugSendTestMaxMs;
  }
  return static_cast<unsigned long>(requestedMs);
}

void applySerialDebugStatus(String status) {
  status.trim();
  if (status.length() == 0) {
    Serial.println("TPOD debug: status text missing");
    return;
  }
  if (!status.startsWith(">")) {
    status = ">" + status;
  }
  requestDisplayWake();
  updateDisplayPower();
  clearModeActive = false;
  clearModeReleaseRequired = false;
  popupActive = false;
  shardScreenActive = true;
  updateShardStatus(status.c_str());
  drawShardIfRequested();
  drawDotFace(true);
  Serial.printf("TPOD debug: status=%s\n", status.c_str());
}

void runSerialSendAnimationTest(const String &args) {
  if (recording || captureBusy || sending) {
    Serial.println("TPOD debug: sendtest skipped while busy");
    return;
  }

  const unsigned long durationMs = parseDebugDurationMs(args);
  requestDisplayWake();
  updateDisplayPower();
  clearModeActive = false;
  clearModeReleaseRequired = false;
  popupActive = false;
  shardScreenActive = true;
  updateShardStatus(">SENDING");
  drawShardIfRequested();

  const bool wasSending = sending;
  sending = true;
  drawDotFace(true);
  Serial.printf("TPOD debug: SENDING animation for %lums\n", durationMs);
  pumpTransferUiFor(durationMs);
  sending = wasSending;

  updateShardStatus(">READY");
  drawShardIfRequested();
  drawDotFace(true);
}

void runSerialRedraw() {
  if (recording || captureBusy || sending) {
    Serial.println("TPOD debug: redraw skipped while busy");
    return;
  }
  const bool wasAsleep = displaySleeping || displayOutputBlanked || displayDimmed;
  requestDisplayWake();
  updateDisplayPower();
  if (!wasAsleep) {
    shardScreenActive = true;
    shardRedrawRequested = true;
    drawShardIfRequested();
  }
  Serial.println("TPOD debug: full redraw");
}

void runSerialLcdReset() {
  if (recording || captureBusy || sending) {
    Serial.println("TPOD debug: lcdreset skipped while busy");
    return;
  }
  requestDisplaySoftRedraw(0);
  updateDisplaySoftRedraw();
  Serial.println("TPOD debug: soft lcd reset");
}

void runSerialWake() {
  if (recording || captureBusy || sending) {
    Serial.println("TPOD debug: wake skipped while busy");
    return;
  }
  const unsigned long startedAt = millis();
  const bool wasAsleep = displaySleeping || displayOutputBlanked || displayDimmed;
  if (displaySleeping || displayOutputBlanked || displayDimmed) {
    restoreDisplayFromSleep();
  } else {
    requestDisplayWake();
    updateDisplayPower();
  }
  if (!wasAsleep) {
    shardScreenActive = true;
    shardRedrawRequested = true;
    drawShardIfRequested();
  }
  Serial.printf("TPOD debug: wake in %lums\n", millis() - startedAt);
}

void runSerialSleepNow() {
  if (recording || captureBusy || sending) {
    Serial.println("TPOD debug: sleepnow skipped while busy");
    return;
  }
  blankDisplayForSleep();
  displaySleeping = true;
  displayDimmed = false;
  Serial.println("TPOD debug: display sleep now");
}

void runSerialRecover() {
  if (recording || captureBusy || sending) {
    Serial.println("TPOD debug: recover skipped while busy");
    return;
  }
  requestDisplayRecovery(0);
  updateDisplayRecovery();
  Serial.println("TPOD debug: recover requested");
}

void printPowerDiagnostics(const char *label) {
  refreshBatteryStatusIfNeeded(true);
  bool pwrPressed = false;
  const bool pwrKnown = pm1Ready && pm1.btnGetState(&pwrPressed) == M5PM1_OK;
  Serial.printf("TPOD power%s: valid=%d ext=%d src=%s mode=%s vbat=%umV vin=%umV 5v=%umV usb=%d pwr=%s reset=%d uptime=%lums\n",
                label,
                batteryStatus.valid ? 1 : 0,
                batteryStatus.externalPower ? 1 : 0,
                batteryStatus.source.c_str(),
                batteryStatus.mode.c_str(),
                batteryStatus.vbatMv,
                batteryStatus.vinMv,
                batteryStatus.fiveVoltMv,
                usbConsoleConnected() ? 1 : 0,
                pwrKnown ? (pwrPressed ? "pressed" : "released") : "unknown",
                static_cast<int>(esp_reset_reason()),
                millis());
}

unsigned long parseMicDiagDurationMs(const String &args) {
  const long requestedMs = args.toInt();
  if (requestedMs <= 0) {
    return 1500;
  }
  if (requestedMs < 200) {
    return 200;
  }
  if (requestedMs > 5000) {
    return 5000;
  }
  return static_cast<unsigned long>(requestedMs);
}

void runSerialMicDiag(const String &args) {
  if (recording || captureBusy || sending) {
    Serial.println("TPOD micdiag: skipped while busy");
    return;
  }
  if (pcmStore == nullptr) {
    Serial.println("TPOD micdiag: PCM buffer unavailable");
    return;
  }

  const unsigned long durationMs = parseMicDiagDurationMs(args);
  const bool clockWasRunning = pdmClockRunning;
  if (!startPdmClock()) {
    Serial.println("TPOD micdiag: PDM clock start failed");
    return;
  }
  i2s_zero_dma_buffer(kI2sPort);
  delay(80);

  int16_t buffer[kPdmReadSamples];
  int16_t minSample = 32767;
  int16_t maxSample = -32768;
  int64_t sum = 0;
  double squareSum = 0.0;
  uint32_t samples = 0;
  uint32_t zeroish = 0;
  uint32_t clipped = 0;
  uint32_t reads = 0;
  uint32_t errors = 0;
  const unsigned long startedAt = millis();

  while (millis() - startedAt < durationMs) {
    size_t bytesRead = 0;
    const esp_err_t err = i2s_read(kI2sPort,
                                   buffer,
                                   sizeof(buffer),
                                   &bytesRead,
                                   pdMS_TO_TICKS(100));
    if (err != ESP_OK) {
      ++errors;
      continue;
    }
    if (bytesRead == 0) {
      continue;
    }
    ++reads;
    const size_t count = bytesRead / sizeof(int16_t);
    for (size_t i = 0; i < count; ++i) {
      const int16_t sample = buffer[i];
      if (sample < minSample) {
        minSample = sample;
      }
      if (sample > maxSample) {
        maxSample = sample;
      }
      if (abs(sample) <= kNoiseGateCounts) {
        ++zeroish;
      }
      if (sample <= -32760 || sample >= 32760) {
        ++clipped;
      }
      sum += sample;
      squareSum += static_cast<double>(sample) * sample;
      ++samples;
    }
  }

  if (!clockWasRunning) {
    stopPdmClock();
  }

  if (samples == 0) {
    Serial.printf("TPOD micdiag: ms=%lu samples=0 reads=%u errors=%u\n",
                  durationMs,
                  static_cast<unsigned>(reads),
                  static_cast<unsigned>(errors));
    return;
  }

  const double mean = static_cast<double>(sum) / samples;
  const double rms = sqrt(squareSum / samples);
  const int peak = max(abs(minSample), abs(maxSample));
  Serial.printf("TPOD micdiag: ms=%lu samples=%u reads=%u errors=%u min=%d max=%d mean=%.1f rms=%.1f peak=%d clipped=%u zeroish=%u\n",
                durationMs,
                static_cast<unsigned>(samples),
                static_cast<unsigned>(reads),
                static_cast<unsigned>(errors),
                minSample,
                maxSample,
                mean,
                rms,
                peak,
                static_cast<unsigned>(clipped),
                static_cast<unsigned>(zeroish));
}

void requestDisplayRecovery(unsigned long delayMs) {
  displayRecoveryPending = true;
  displayRecoveryAt = millis() + delayMs;
  lastDisplayActivityAt = millis();
}

void requestDisplaySoftRedraw(unsigned long delayMs) {
  displaySoftRedrawPending = true;
  displaySoftRedrawAt = millis() + delayMs;
  lastDisplayActivityAt = millis();
}

bool handleBleControlCommand(const std::string &value) {
  String command(value.c_str());
  command.trim();
  if (command.length() == 0) {
    return false;
  }

  String lower = command;
  lower.toLowerCase();
  if (lower == "lcdreset" ||
      lower == "displayreset" ||
      lower == "display_reset" ||
      lower == "tpod|lcdreset" ||
      lower == "tpod|displayreset" ||
      lower == "tpodctrl|lcdreset" ||
      lower == "ctrl|lcdreset") {
    requestDisplaySoftRedraw(kDisplayRecoveryDelayMs);
    Serial.println("TPOD BLE: soft display reset requested");
    return true;
  }

  if (lower == "redraw" ||
      lower == "displayredraw" ||
      lower == "display_redraw" ||
      lower == "tpod|redraw" ||
      lower == "tpodctrl|redraw" ||
      lower == "ctrl|redraw") {
    requestDisplayWake();
    shardScreenActive = true;
    shardRedrawRequested = true;
    Serial.println("TPOD BLE: redraw requested");
    return true;
  }

  if (lower == "reboot" ||
      lower == "restart" ||
      lower == "tpod|reboot" ||
      lower == "tpodctrl|reboot" ||
      lower == "ctrl|reboot") {
    systemRestartRequested = true;
    Serial.println("TPOD BLE: restart requested");
    return true;
  }

  return false;
}

bool displayRecoveryBusy() {
  return recording || captureBusy || sending || pairingModeActive ||
         pairingConnectedNoticeActive;
}

void repaintDisplayAfterRecovery(const char *logMessage) {
  if (clearModeActive) {
    disarmClearModeState(false);
    shardStatus = ">READY";
  }
  shardRedrawRequested = false;
  shardFaceRedrawRequested = false;
  shardConsoleRedrawRequested = false;
  shardTaskRedrawRequested = false;
  reinitializeDisplayController(false);
  lastDisplayActivityAt = millis();
  nextDisplayHealthReinitAt =
      kDisplayHealthReinitMs == 0 ? 0 : millis() + kDisplayHealthReinitMs;
  shardScreenActive = true;
  shardRedrawRequested = true;
  drawShardIfRequested();
  setBacklightDuty(TFT_BACKLIGHT_ACTIVE_DUTY);
  Serial.println(logMessage);
}

void prepareDisplayForSystemRestart() {
  if (clearModeActive) {
    disarmClearModeState(false);
    shardStatus = ">READY";
  }
  tft.wakeup();
  tft.fillScreen(TFT_BLACK);
  forceBacklightOff();
  tft.sleep();
  hardResetDisplayPanel();
  delay(kDisplayResetHighMs);
}

void updateDisplayRecovery() {
  if (!displayRecoveryPending || millis() < displayRecoveryAt) {
    return;
  }
  if (displayRecoveryBusy()) {
    displayRecoveryAt = millis() + 250;
    return;
  }

  displayRecoveryPending = false;
  repaintDisplayAfterRecovery("Display recovery repaint");
}

void updateDisplaySoftRedraw() {
  if (!displaySoftRedrawPending || millis() < displaySoftRedrawAt) {
    return;
  }
  if (displayRecoveryBusy()) {
    displaySoftRedrawAt = millis() + 250;
    return;
  }

  displaySoftRedrawPending = false;
  if (clearModeActive) {
    disarmClearModeState(false);
    shardStatus = ">READY";
  }
  tft.wakeup();
  tft.setBrightness(255);
  displaySleeping = false;
  displayDimmed = false;
  displayOutputBlanked = false;
  lastDisplayActivityAt = millis();
  displayWakeGuardUntil = lastDisplayActivityAt + kDisplayWakeGuardMs;
  resetDisplayRenderState();
  shardScreenActive = true;
  shardRedrawRequested = true;
  drawTpodScreen();
  setBacklightDuty(TFT_BACKLIGHT_ACTIVE_DUTY);
  Serial.println("Display soft reset redraw");
}

void updateUsbDisplayRecovery() {
  const bool connected = usbConsoleConnected();
  if (!usbConsoleStateKnown) {
    usbConsoleStateKnown = true;
    lastUsbConsoleConnected = connected;
    return;
  }
  if (connected == lastUsbConsoleConnected) {
    return;
  }

  lastUsbConsoleConnected = connected;
  Serial.printf("USB console %s; display recovery skipped\n",
                connected ? "connected" : "disconnected");
  batteryIndicatorRedrawRequested = true;
}

void updateDisplayHealth() {
  if (kDisplayHealthReinitMs == 0) {
    nextDisplayHealthReinitAt = 0;
    return;
  }

  if (displayRecoveryPending || displayRecoveryBusy() || !shardScreenActive ||
      displaySleeping || displayDimmed) {
    nextDisplayHealthReinitAt = millis() + kDisplayHealthReinitMs;
    return;
  }

  const bool shouldKeepVisible = bleClientConnected || usbConsoleConnected() ||
                                 externalPowerRecentlySeen() ||
                                 (batteryStatus.valid && batteryStatus.externalPower);
  if (!shouldKeepVisible) {
    nextDisplayHealthReinitAt = millis() + kDisplayHealthReinitMs;
    return;
  }

  const unsigned long now = millis();
  if (nextDisplayHealthReinitAt == 0) {
    nextDisplayHealthReinitAt = now + kDisplayHealthReinitMs;
    return;
  }
  if (now < nextDisplayHealthReinitAt) {
    return;
  }

  nextDisplayHealthReinitAt = now + kDisplayHealthReinitMs;
  requestDisplayRecovery(0);
}

void updateStartupDisplayRecovery() {
  if (!displayStartupRecoveryPending || millis() < displayStartupRecoveryAt) {
    return;
  }
  if (displayRecoveryBusy()) {
    displayStartupRecoveryAt = millis() + 250;
    return;
  }

  displayStartupRecoveryPending = false;
  repaintDisplayAfterRecovery("Display startup repaint");
}

void printButtonDiagnostics() {
  bool pwrPressed = false;
  const bool pwrKnown = pm1Ready && pm1.btnGetState(&pwrPressed) == M5PM1_OK;
  Serial.printf("TPOD buttons: G%d raw=%d held=%s, G%d raw=%d held=%s, G%d raw=%d held=%s, PWR=%s, display=%s/%s, ext_power=%s, vbat=%umV\n",
                BUTTON_PREV_PIN,
                digitalRead(BUTTON_PREV_PIN),
                button1Held() ? "yes" : "no",
                BUTTON_NEXT_PIN,
                digitalRead(BUTTON_NEXT_PIN),
                button2Held() ? "yes" : "no",
                BUTTON_CLEAR_PIN,
                digitalRead(BUTTON_CLEAR_PIN),
                button3Held() ? "yes" : "no",
                pwrKnown ? (pwrPressed ? "pressed" : "released") : "unknown",
                displaySleeping ? "sleep" : (displayDimmed ? "dim" : "awake"),
                displayOutputBlanked ? "blanked" : "drawn",
                batteryStatus.externalPower ? "yes" : "no",
                batteryStatus.vbatMv);
}

void printSerialDebugHelp() {
  Serial.println("TPOD debug commands:");
  Serial.println("  sendtest [ms]  - animate SENDING without BLE audio");
  Serial.println("  status <text>  - set console status, e.g. status SENDING");
  Serial.println("  redraw         - repaint the TPOD screen");
  Serial.println("  lcdreset       - wake and repaint without LCD hardware reset");
  Serial.println("  wake           - simulate a display wake/redraw");
  Serial.println("  sleepnow       - blank the display immediately");
  Serial.println("  recover        - run the LCD recovery repaint");
  Serial.println("  micdiag [ms]   - print raw PDM microphone statistics");
  Serial.println("  power          - print battery, USB, and reset diagnostics");
  Serial.println("  buttons        - print button, PWR, display, and power state");
  Serial.println("  language [en|ja] - print or change the persisted display language");
  Serial.println("  reboot         - restart TPOD and print fresh boot diagnostics");
  Serial.println("  ready          - return to >READY");
  Serial.println("  help           - show this list");
}

void runSerialDebugCommand(String command) {
  command.trim();
  if (command.length() == 0) {
    return;
  }

  String lower = command;
  lower.toLowerCase();
  const int space = lower.indexOf(' ');
  const String verb = space >= 0 ? lower.substring(0, space) : lower;
  String args = space >= 0 ? command.substring(space + 1) : "";
  args.trim();

  if (verb == "sendtest" || verb == "send") {
    runSerialSendAnimationTest(args);
  } else if (verb == "status") {
    applySerialDebugStatus(args);
  } else if (verb == "redraw") {
    runSerialRedraw();
  } else if (verb == "lcdreset") {
    runSerialLcdReset();
  } else if (verb == "wake") {
    runSerialWake();
  } else if (verb == "sleepnow") {
    runSerialSleepNow();
  } else if (verb == "recover") {
    runSerialRecover();
  } else if (verb == "micdiag") {
    runSerialMicDiag(args);
  } else if (verb == "power") {
    printPowerDiagnostics("");
  } else if (verb == "buttons") {
    refreshBatteryStatusIfNeeded(true);
    printButtonDiagnostics();
  } else if (verb == "language" || verb == "lang") {
    if (args.length() > 0) {
      const std::string payload = std::string(kTpodLanguagePrefix) + args.c_str();
      if (!parseTpodLanguageMessage(payload)) {
        Serial.println("TPOD debug: language must be en or ja");
        return;
      }
    }
    Serial.printf("TPOD language: %s\n", shardLanguage.c_str());
  } else if (verb == "reboot" || verb == "restart") {
    Serial.println("TPOD debug: restart now");
    Serial.flush();
    delay(20);
    ESP.restart();
  } else if (verb == "ready") {
    applySerialDebugStatus(">READY");
  } else if (verb == "help" || verb == "?") {
    printSerialDebugHelp();
  } else {
    Serial.printf("TPOD debug: unknown command '%s'\n", command.c_str());
    printSerialDebugHelp();
  }
}

void handleSerialDebugCommands() {
  static String command;
  while (Serial.available() > 0) {
    const char ch = static_cast<char>(Serial.read());
    if (ch == '\r') {
      continue;
    }
    if (ch == '\n') {
      runSerialDebugCommand(command);
      command = "";
      continue;
    }
    if (command.length() < 96 && static_cast<uint8_t>(ch) >= 0x20) {
      command += ch;
    }
  }
}

void enterClearMode() {
  if (popupActive || recording || sending || taskLineCount() <= 0) {
    return;
  }
  clearModeActive = true;
  clearModeReleaseRequired = false;
  clampSelectedTask();
  updateShardStatus(">CLEAR TASK");
  if (shardScreenActive && !recording && !sending && taskLineCount() > 0) {
    drawTaskSelectionChange(renderedSelectedTaskIndex, selectedTaskIndex);
  } else {
    shardTaskRedrawRequested = true;
  }
}

void cancelClearMode() {
  const int previousIndex = selectedTaskIndex;
  clearModeActive = false;
  clearModeReleaseRequired = true;
  updateShardStatus(">READY");
  if (shardScreenActive && !recording && !sending && taskLineCount() > 0) {
    drawTaskSelectionChange(previousIndex, -1);
  } else {
    shardTaskRedrawRequested = true;
  }
}

void moveClearSelection(int delta) {
  if (!clearModeActive || popupActive) {
    return;
  }
  const int count = taskLineCount();
  if (count <= 0) {
    selectedTaskIndex = 0;
    shardTaskRedrawRequested = true;
    return;
  }
  const int previousIndex = selectedTaskIndex;
  selectedTaskIndex += delta;
  clampSelectedTask();
  if (shardStatus != ">CLEAR TASK") {
    updateShardStatus(">CLEAR TASK");
  }
  if (shardScreenActive && !recording && !sending) {
    drawTaskSelectionChange(previousIndex, selectedTaskIndex);
  } else {
    shardTaskRedrawRequested = true;
  }
}

bool removeTaskAtIndex(int removeIndex) {
  const int count = taskLineCount();
  if (removeIndex < 0 || removeIndex >= count) {
    return false;
  }

  String rebuilt = "";
  for (int index = 0; index < count; ++index) {
    if (index == removeIndex) {
      continue;
    }
    String line = taskLineAt(index);
    line.trim();
    if (line.length() == 0) {
      continue;
    }
    if (rebuilt.length() > 0) {
      rebuilt += "\n";
    }
    rebuilt += line;
  }

  shardTask = rebuilt.length() > 0 ? rebuilt : String(defaultTaskText());
  if (selectedTaskIndex >= taskLineCount()) {
    selectedTaskIndex = taskLineCount() - 1;
  }
  clampSelectedTask();
  saveShardSnapshot();
  Serial.printf("TPOD shard applied: status=%s tasks=%d\n",
                shardStatus.c_str(),
                taskLineCount());
  return true;
}

void clearSelectedTask() {
  if (!clearModeActive || popupActive) {
    return;
  }
  if (!clearModeStatusActive() ||
      taskLineCount() <= 0 ||
      selectedTaskIndex < 0 ||
      selectedTaskIndex >= kTaskMaxVisible ||
      renderedSelectedTaskIndex != selectedTaskIndex ||
      !displayCanDraw()) {
    cancelClearMode();
    return;
  }

  const String taskId = taskIdAt(selectedTaskIndex);
  const String message = taskId.length() > 0 ? "CLEAR|" + taskId : "";
  const int previousIndex = selectedTaskIndex;
  const bool removed = removeTaskAtIndex(selectedTaskIndex);
  clearModeActive = false;
  clearModeReleaseRequired = true;
  updateShardStatus(">READY");
  if (shardScreenActive && !recording && !sending) {
    if (removed) {
      shardTaskRedrawRequested = true;
    } else {
      drawTaskSelectionChange(previousIndex, -1);
    }
  } else {
    shardTaskRedrawRequested = true;
  }
  drawShardIfRequested();
  if (bleClientConnected && message.length() > 0) {
    const bool delivered = indicateText(message);
    Serial.printf("TPOD clear sync: id=%s delivered=%d\n",
                  taskId.c_str(),
                  delivered ? 1 : 0);
  }
}

void handleButton1Press(unsigned long now) {
  button1PressedAt = now;
  button1VoiceStarted = false;
  Serial.printf("BTN1 press: ble=%d clear=%d rec=%d sending=%d full=%d\n",
                bleClientConnected ? 1 : 0,
                clearModeActive ? 1 : 0,
                recording ? 1 : 0,
                sending ? 1 : 0,
                recordingFull ? 1 : 0);

  if (!clearModeActive && !recording && !sending && !recordingFull) {
    startRecording();
    button1VoiceStarted = recording;
  }
}

void handleButton1Hold(unsigned long now) {
  if (!clearModeActive || button1VoiceStarted || sending || recordingFull) {
    return;
  }
  if (now - button1PressedAt >= kVoicePressMinMs) {
    cancelClearMode();
    button1PressedAt = 0;
    button1VoiceStarted = false;
    Serial.println("TPOD clear mode cancelled by BTN1 hold");
  }
}

void handleButton1Release(unsigned long now) {
  const unsigned long heldMs = button1PressedAt == 0 ? 0 : now - button1PressedAt;

  if (button1VoiceStarted || recording) {
    button1VoiceStarted = false;
    if (heldMs >= kVoicePressMinMs || recordedSamples >= (PDM_SAMPLE_RATE / 3)) {
      stopRecordingAndSend();
    } else {
      discardShortRecording();
      if (clearModeActive) {
        clearSelectedTask();
      }
    }
    button1PressedAt = 0;
    return;
  }

  if (clearModeActive) {
    clearSelectedTask();
  }
  button1PressedAt = 0;
}

void handleButton2Release(unsigned long heldMs) {
  (void)heldMs;
  if (recording || sending || popupActive) {
    return;
  }
  if (!clearModeActive) {
    return;
  }
  moveClearSelection(1);
}

void handleButton3Release(unsigned long heldMs) {
  if (recording || sending || popupActive) {
    return;
  }
  if (!clearModeActive) {
    enterClearMode();
  } else if (heldMs >= kClearCancelHoldMs) {
    cancelClearMode();
  } else {
    moveClearSelection(-1);
  }
}

void drawPairingScreen() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextWrap(false, false);
  tft.setTextColor(terminalGreen(), TFT_BLACK);
  tft.setFont(&fonts::Font0);
  tft.setTextDatum(textdatum_t::middle_center);
  tft.drawString("TPOD PAIR", TFT_WIDTH / 2, 12);
  tft.setTextColor(TFT_WHITE, TFT_WHITE);
  tft.qrcode(pairingQrPayload.c_str(), 24, 24, 192, 2, true);
  tft.setTextColor(terminalGreen(), TFT_BLACK);
  tft.drawString("SCAN IN APP", TFT_WIDTH / 2, 221);
  tft.setTextDatum(textdatum_t::top_left);
}

void drawPairingConnectedScreen() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextWrap(false, false);
  tft.setTextColor(terminalGreen(), TFT_BLACK);
  tft.setFont(&fonts::Font0);
  tft.setTextDatum(textdatum_t::middle_center);
  tft.drawString("TPOD LINKED", TFT_WIDTH / 2, 94);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString("CONNECTED", TFT_WIDTH / 2, 122);
  tft.setTextColor(dimGreen(), TFT_BLACK);
  tft.drawString("OPENING TPOD...", TFT_WIDTH / 2, 151);
  tft.setTextDatum(textdatum_t::top_left);
}

void leavePairingMode() {
  pairingModeActive = false;
  pairingModeUntil = 0;
  pairingConnectedNoticeRequested = false;
  applyBleIdlePower();
  if (!bleClientConnected) {
    startBleAdvertising(false);
  }
  shardRedrawRequested = true;
}

void completePairingMode() {
  if (!pairingModeActive) {
    return;
  }
  pairingModeActive = false;
  pairingModeUntil = 0;
  pairingConnectedNoticeRequested = true;
  requestDisplayWake();
}

void enterPairingMode() {
  pairingChordReleaseRequired = true;
  clearModeActive = false;
  clearModeReleaseRequired = false;
  if (bleClientConnected) {
    pairingModeActive = false;
    pairingModeUntil = 0;
    pairingConnectedNoticeRequested = true;
    return;
  }
  pairingModeActive = true;
  pairingModeUntil = millis() + kPairingModeMs;
  applyBleActivePower();
  startBleAdvertising(true);
  drawPairingScreen();
  Serial.printf("TPOD QR pairing active: %s\n", pairingQrPayload.c_str());
}

void syncButtonStates(bool b1, bool b2, bool b3, unsigned long now) {
  button1Last = b1;
  button2Last = b2;
  button3Last = b3;
  button1ChangedAt = now;
  button2ChangedAt = now;
  button3ChangedAt = now;
  button1PressedAt = 0;
  button1VoiceStarted = false;
}

void handleButtons() {
  const unsigned long now = millis();
  const bool b1 = button1Held();
  const bool b2 = button2Held();
  const bool b3 = button3Held();
  const bool pwr = powerButtonHeld();
  (void)pwr;
  const bool wakeInputHeld = actionButtonHeld(b1, b2, b3);

  if (wakeInputHeld) {
    if (displaySleeping || displayOutputBlanked || displayDimmed) {
      // The first press after backlight sleep is reserved for waking TPOD.
      // Require a full release before any recording or task action can run.
      wakeButtonReleaseRequired = true;
      displayWakeRequested = false;
      lastDisplayActivityAt = now;
      restoreDisplayFromSleep();
    } else {
      requestDisplayWake();
    }
  }

  if (pairingModeActive) {
    if (now >= pairingModeUntil) {
      leavePairingMode();
    }
    syncButtonStates(b1, b2, b3, now);
    return;
  }

  if (pairingChordReleaseRequired) {
    if (!b1 && !b2 && !b3) {
      pairingChordReleaseRequired = false;
    }
    syncButtonStates(b1, b2, b3, now);
    return;
  }

  // A held action button wakes the ESP32-S3 from deep sleep. Consume that
  // press so waking the device never also starts recording or changes a task.
  if (wakeButtonReleaseRequired) {
    if (!wakeInputHeld) {
      wakeButtonReleaseRequired = false;
    }
    syncButtonStates(b1, b2, b3, now);
    return;
  }

  if (clearModeReleaseRequired) {
    if (!b1 && !b2 && !b3) {
      clearModeReleaseRequired = false;
    }
    syncButtonStates(b1, b2, b3, now);
    return;
  }

  if (b1 && b2 && b3) {
    if (pairingChordStartedAt == 0) {
      pairingChordStartedAt = now;
    }
    if (now - pairingChordStartedAt >= kPairingHoldMs) {
      pairingChordStartedAt = 0;
      syncButtonStates(b1, b2, b3, now);
      enterPairingMode();
    }
    return;
  }
  if (pairingChordStartedAt != 0) {
    pairingChordStartedAt = 0;
    syncButtonStates(b1, b2, b3, now);
    return;
  }

  if (b1 != button1Last && now - button1ChangedAt >= kButtonDebounceMs) {
    button1ChangedAt = now;
    button1Last = b1;
    if (b1) {
      handleButton1Press(now);
    } else {
      handleButton1Release(now);
    }
  }
  if (b1) {
    handleButton1Hold(now);
  }

  if (b2 != button2Last && now - button2ChangedAt >= kButtonDebounceMs) {
    const unsigned long heldMs = button2ChangedAt == 0 ? 0 : now - button2ChangedAt;
    button2ChangedAt = now;
    button2Last = b2;
    if (!b2) {
      handleButton2Release(heldMs);
    }
  }

  if (b3 != button3Last && now - button3ChangedAt >= kButtonDebounceMs) {
    const unsigned long heldMs = button3ChangedAt == 0 ? 0 : now - button3ChangedAt;
    button3ChangedAt = now;
    button3Last = b3;
    if (!b3) {
      handleButton3Release(heldMs);
    }
  }
}

void logRecordingProgress() {
  const unsigned long now = millis();
  if (now - lastStatusAt >= 1000) {
    lastStatusAt = now;
    const float seconds = static_cast<float>(recordedSamples) / PDM_SAMPLE_RATE;
    Serial.printf("Recording %.1fs / max %us\n", seconds, kMaxRecordSeconds);
  }
}

uint32_t idleLoopDelayMs() {
  if (displaySleeping) {
    return 15;
  }
  if (displayDimmed &&
      !consoleTypeActive &&
      !consoleDotLoopActive &&
      !taskAddAnimActive &&
      !popupActive &&
      !shardRedrawRequested &&
      !shardFaceRedrawRequested &&
      !shardConsoleRedrawRequested &&
      !shardTaskRedrawRequested) {
    return 60;
  }
  return 15;
}

class ServerCallbacks final : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer *server, ble_gap_conn_desc *desc) override {
    bleClientConnected = true;
    activeConnHandle = desc->conn_handle;
    lastBleActivityAt = millis();
    const uint16_t connectedMtu = server->getPeerMTU(activeConnHandle);
    peerMtu = connectedMtu >= kMinBleMtuBytes ? connectedMtu : kMinBleMtuBytes;
    applyBleIdlePower();
    applyBleIdleConnectionParams();
    server->setDataLen(activeConnHandle, 251);
    shardScreenActive = true;
    completePairingMode();
    if (pendingRecording && dataPacketCount > 0) {
      pendingRecordingSendRequested = true;
      updateShardStatus(">WAIT PHONE");
    } else {
      updateShardStatus(">READY");
    }
    Serial.printf("BLE client connected, mtu=%u\n", static_cast<unsigned>(peerMtu));
  }

  void onConnect(NimBLEServer *server) override {
    bleClientConnected = true;
    lastBleActivityAt = millis();
    peerMtu = kMinBleMtuBytes;
    applyBleIdlePower();
    shardScreenActive = true;
    completePairingMode();
    if (pendingRecording && dataPacketCount > 0) {
      pendingRecordingSendRequested = true;
      updateShardStatus(">WAIT PHONE");
    } else {
      updateShardStatus(">READY");
    }
    Serial.println("BLE client connected");
  }

  void onDisconnect(NimBLEServer *server) override {
    bleClientConnected = false;
    activeConnHandle = 0;
    lastBleActivityAt = 0;
    peerMtu = kMinBleMtuBytes;
    if (sending && dataPacketCount > 0) {
      pendingRecording = true;
    }
    recording = false;
    sending = false;
    clearModeActive = false;
    clearModeReleaseRequired = false;
    shardScreenActive = true;
    updateShardStatus(pendingRecording ? ">WAIT PHONE" : ">READY");
    Serial.println("BLE client disconnected");
    if (pendingRecording && dataPacketCount > 0) {
      applyBleActivePower();
      startBleAdvertising(true);
    } else {
      applyBleIdlePower();
      startBleAdvertising(false);
    }
  }

  void onMTUChange(uint16_t mtu, ble_gap_conn_desc *desc) override {
    if (mtu < kMinBleMtuBytes) {
      peerMtu = kMinBleMtuBytes;
    } else if (mtu > kBleMtuBytes) {
      peerMtu = kBleMtuBytes;
    } else {
      peerMtu = mtu;
    }
    Serial.printf("BLE MTU changed: %u\n", static_cast<unsigned>(peerMtu));
  }
};

class RxCallbacks final : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *characteristic) override {
    const std::string value = characteristic->getValue();
    lastBleActivityAt = millis();
    if (value == "PING") {
      return;
    }
    if (handleBleControlCommand(value)) {
      return;
    }
    if (handleBatterySyncCommand(value)) {
      return;
    }
    if (value.compare(0, strlen(kTpodShardPrefix), kTpodShardPrefix) == 0 ||
        value.compare(0, strlen(kTpodPopupPrefix), kTpodPopupPrefix) == 0 ||
        value.compare(0, strlen(kTpodLanguagePrefix), kTpodLanguagePrefix) == 0) {
      queueShardMessageFromBle(value);
      Serial.println("TPOD display queued");
    }
  }
};

class TxCallbacks final : public NimBLECharacteristicCallbacks {
  void onStatus(NimBLECharacteristic *characteristic, Status status, int code) override {
    if (status == SUCCESS_INDICATE) {
      indicationDone = true;
      return;
    }
    if (status == ERROR_INDICATE_DISABLED ||
        status == ERROR_GATT ||
        status == ERROR_NO_CLIENT ||
        status == ERROR_INDICATE_TIMEOUT ||
        status == ERROR_INDICATE_FAILURE) {
      indicationFailed = true;
      Serial.printf("Indication status error: status=%d code=%d\n",
                    static_cast<int>(status),
                    code);
    }
  }
};

void setupBle() {
  NimBLEDevice::init(kDeviceName);
  applyBleIdlePower();
  NimBLEDevice::setMTU(kBleMtuBytes);
  const std::string address = NimBLEDevice::getAddress().toString();
  pairingQrPayload = "TPODPAIR|" + String(address.c_str());

  bleServer = NimBLEDevice::createServer();
  bleServer->setCallbacks(new ServerCallbacks());

  NimBLEService *service = bleServer->createService(kServiceUuid);
  NimBLECharacteristic *rxCharacteristic =
      service->createCharacteristic(kRxCharacteristicUuid,
                                    NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  rxCharacteristic->setCallbacks(new RxCallbacks());

  txCharacteristic =
      service->createCharacteristic(kTxCharacteristicUuid,
                                    NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::INDICATE);
  txCharacteristic->setCallbacks(new TxCallbacks());
  txCharacteristic->setValue("");
  service->start();

  startBleAdvertising(pendingRecording && dataPacketCount > 0);
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(200);

  const esp_sleep_wakeup_cause_t wakeCause = esp_sleep_get_wakeup_cause();
  Serial.printf("Reset reason=%d wake_cause=%d\n",
                static_cast<int>(esp_reset_reason()),
                static_cast<int>(wakeCause));
  const bool wokeFromDeepSleepButton = wakeCause == ESP_SLEEP_WAKEUP_EXT1;
  wakeButtonReleaseRequired = wokeFromDeepSleepButton;
  if (wakeButtonReleaseRequired) {
    Serial.println("Woke from deep sleep; release the wake button to continue");
  }

  setupDisplay(false);
  setupPowerMonitor();
  refreshBatteryStatusIfNeeded(true);
  printPowerDiagnostics(" boot");
  setupButtons();
  if (actionButtonHeld()) {
    wakeButtonReleaseRequired = true;
    Serial.println("Startup button hold detected; release buttons to enable actions");
  }
  syncButtonStates(button1Held(), button2Held(), button3Held(), millis());
  initShardStorage();
  setupPacketStore();
  setupPdmMic();
  setupCaptureTask();
  loadShardSnapshot();
  setupPendingRecordingStorage();
  setupBle();

  Serial.println("M5StampS3 BAT ADPCM BLE mic ready");
  Serial.printf("PDM mic: CLK GPIO%d, DAT GPIO%d, sample_rate=%d\n",
                PDM_CLK_PIN,
                PDM_DATA_PIN,
                PDM_SAMPLE_RATE);
  Serial.printf("TFT pins: RST GPIO%d, CS GPIO%d, DC GPIO%d, MOSI GPIO%d, SCLK GPIO%d, BLK GPIO%d\n",
                TFT_RST_PIN, TFT_CS_PIN, TFT_DC_PIN, TFT_MOSI_PIN, TFT_SCLK_PIN, TFT_BLK_PIN);
  drawTpodScreen();
  setBacklightDuty(TFT_BACKLIGHT_ACTIVE_DUTY);
  lastDisplayActivityAt = millis();
  displayWakeGuardUntil = lastDisplayActivityAt + kDisplayWakeGuardMs;
  if (kDisplayStartupRecoveryDelayMs > 0) {
    displayStartupRecoveryPending = true;
    displayStartupRecoveryAt = millis() + kDisplayStartupRecoveryDelayMs;
  }
}

void loop() {
  const unsigned long now = millis();
  handleSerialDebugCommands();
  if (systemRestartRequested) {
    Serial.println("TPOD restart now");
    Serial.flush();
    prepareDisplayForSystemRestart();
    delay(100);
    ESP.restart();
  }
  handlePendingShardMessage();
  handleButtons();
  updateDisplayPower();
  updateStartupDisplayRecovery();
  updateUsbDisplayRecovery();
  updateDisplaySoftRedraw();
  updateDisplayRecovery();
  updateDisplayHealth();
  updateChargePolicy();
  updateDeepSleep();
  updateBleConnectionHealth();

  if (pairingConnectedNoticeRequested) {
    pairingConnectedNoticeRequested = false;
    pairingConnectedNoticeActive = true;
    pairingConnectedNoticeUntil = now + 1300;
    drawPairingConnectedScreen();
  }

  if (pairingConnectedNoticeActive) {
    if (now < pairingConnectedNoticeUntil) {
      delay(15);
      return;
    }
    pairingConnectedNoticeActive = false;
    shardScreenActive = true;
    shardRedrawRequested = true;
  }

  if (pairingModeActive) {
    delay(15);
    return;
  }

  if (pendingRecordingSendRequested && pendingRecording && bleClientConnected &&
      !recording && !sending) {
    sendRecording();
    return;
  }

  if (recordingFull && !sending) {
    stopRecordingAndSend();
    return;
  }

  if (recording) {
    updateConsoleAnimationIfNeeded();
    logRecordingProgress();
    delay(5);
  } else {
    updateBatteryIndicatorIfNeeded();
    updateBatteryTelemetryIfNeeded();
    drawShardIfRequested();
    updateConsoleAnimationIfNeeded();
    updateTaskAddAnimationIfNeeded();
    updatePopupProgressIfNeeded();
    if (shardScreenActive && displayCanDraw() && !sending && millis() >= nextShardFaceAt) {
      drawDotFace();
    }
    delay(idleLoopDelayMs());
  }
}
