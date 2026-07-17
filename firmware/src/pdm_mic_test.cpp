#include <Arduino.h>
#include <driver/i2s.h>
#include <esp_err.h>
#include <math.h>

#ifndef PDM_CLK_PIN
#define PDM_CLK_PIN 10
#endif

#ifndef PDM_DATA_PIN
#define PDM_DATA_PIN 11
#endif

#ifndef PDM_SAMPLE_RATE
#define PDM_SAMPLE_RATE 16000
#endif

#ifndef PDM_SERIAL_BAUD
#define PDM_SERIAL_BAUD 921600
#endif

#ifndef PDM_USE_RIGHT_CHANNEL
#define PDM_USE_RIGHT_CHANNEL 0
#endif

#ifndef PDM_USE_DSR_16S
#define PDM_USE_DSR_16S 0
#endif

namespace {
constexpr i2s_port_t kI2sPort = I2S_NUM_0;
constexpr size_t kSamplesPerFrame = 256;
uint16_t frameSeq = 0;

struct __attribute__((packed)) PcmFrameHeader {
  char magic[4];
  uint16_t sampleCount;
  uint16_t sequence;
  uint32_t millisNow;
  uint16_t rms;
  uint16_t peak;
};

void haltWithError(const char *label, esp_err_t err) {
  Serial.printf("ERROR %s: %s (%d)\n", label, esp_err_to_name(err), static_cast<int>(err));
  while (true) {
    delay(1000);
  }
}

void setupPdmMic() {
  i2s_config_t config = {};
  config.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_RX | I2S_MODE_PDM);
  config.sample_rate = PDM_SAMPLE_RATE;
  config.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  config.channel_format = PDM_USE_RIGHT_CHANNEL ? I2S_CHANNEL_FMT_ONLY_RIGHT : I2S_CHANNEL_FMT_ONLY_LEFT;
  config.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  config.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
  config.dma_buf_count = 4;
  config.dma_buf_len = kSamplesPerFrame;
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

  err = i2s_set_pdm_rx_down_sample(kI2sPort, PDM_USE_DSR_16S ? I2S_PDM_DSR_16S : I2S_PDM_DSR_8S);
  if (err != ESP_OK) {
    haltWithError("i2s_set_pdm_rx_down_sample", err);
  }
  i2s_zero_dma_buffer(kI2sPort);
}

void sendFrame(const int16_t *samples, size_t sampleCount) {
  int64_t sumSquares = 0;
  int32_t peak = 0;
  for (size_t i = 0; i < sampleCount; ++i) {
    const int32_t sample = samples[i];
    const int32_t absSample = abs(sample);
    if (absSample > peak) {
      peak = absSample;
    }
    sumSquares += static_cast<int64_t>(sample) * sample;
  }

  const float meanSquares = sampleCount > 0 ? static_cast<float>(sumSquares) / sampleCount : 0.0f;
  const uint16_t rms = static_cast<uint16_t>(min(32767, static_cast<int>(sqrtf(meanSquares))));

  const PcmFrameHeader header = {
      {'P', 'D', 'M', '1'},
      static_cast<uint16_t>(sampleCount),
      frameSeq++,
      millis(),
      rms,
      static_cast<uint16_t>(min(32767, peak)),
  };

  Serial.write(reinterpret_cast<const uint8_t *>(&header), sizeof(header));
  Serial.write(reinterpret_cast<const uint8_t *>(samples), sampleCount * sizeof(int16_t));
}
}  // namespace

void setup() {
  Serial.begin(PDM_SERIAL_BAUD);
  delay(1200);
  Serial.printf("\nPDM_MIC_TEST sample_rate=%d clk=G%d data=G%d channel=%s baud=%d\n",
                PDM_SAMPLE_RATE,
                PDM_CLK_PIN,
                PDM_DATA_PIN,
                PDM_USE_RIGHT_CHANNEL ? "right" : "left",
                PDM_SERIAL_BAUD);
  Serial.printf("PDM_DSR=%s\n", PDM_USE_DSR_16S ? "16S" : "8S");
  setupPdmMic();
  Serial.println("PDM_STREAM_BEGIN");
}

void loop() {
  int16_t samples[kSamplesPerFrame] = {};
  size_t bytesRead = 0;
  const esp_err_t err = i2s_read(kI2sPort, samples, sizeof(samples), &bytesRead, pdMS_TO_TICKS(1000));
  if (err != ESP_OK) {
    Serial.printf("ERROR i2s_read: %s (%d)\n", esp_err_to_name(err), static_cast<int>(err));
    delay(250);
    return;
  }

  const size_t sampleCount = bytesRead / sizeof(int16_t);
  if (sampleCount > 0) {
    sendFrame(samples, sampleCount);
  }
}
