#include "BeatDriver.h"
#include <Arduino.h>
#include <FastLED.h>
#include <driver/i2s.h>

#ifndef WS2812_NUM_LEDS
#define WS2812_NUM_LEDS 6
#endif
#define COLOR_ORDER GRB
#define CHIPSET WS2811

static const char *TAG = "main";

#define SAMPLE_RATE 16000
#define N 64
#define LOWPASS 350

#define I2S_PORT I2S_NUM_0

#define LED_IDLE 20
#define LED_PEAK 127
#define BLOCKS_PER_REPORT 4

int32_t sBuffer[N];

CRGB leds[WS2812_NUM_LEDS];

BeatDriver beatDriver(SAMPLE_RATE, N, LOWPASS);

void updateLeds(uint8_t brightness) {
  fill_solid(leds, WS2812_NUM_LEDS, CRGB(brightness, brightness, brightness));
  FastLED.show();
}

void setup_i2s() {
  const i2s_config_t i2s_config = {
      .mode = i2s_mode_t(I2S_MODE_MASTER | I2S_MODE_RX),
      .sample_rate = SAMPLE_RATE,
      // The INMP441 requires 64 clocks per stereo frame, so each slot must be 32 bits.
      .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
      .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
      .communication_format = i2s_comm_format_t(I2S_COMM_FORMAT_STAND_I2S),
      .intr_alloc_flags = 0,
      .dma_buf_count = 8,
      .dma_buf_len = N,
      .use_apll = false};

  i2s_driver_install(I2S_PORT, &i2s_config, 0, NULL);

  const i2s_pin_config_t pin_config = {.bck_io_num = I2S_SCK,
                                       .ws_io_num = I2S_WS,
                                       .data_out_num = -1,
                                       .data_in_num = I2S_SD};

  i2s_set_pin(I2S_PORT, &pin_config);
  i2s_start(I2S_PORT);
}

void setup() {
  Serial.begin(115200);
  ESP_LOGI(TAG, "LOWPASS: %i", LOWPASS);
  ESP_LOGI(TAG, "N: %i", N);

  FastLED.addLeds<CHIPSET, WS2812_PIN, COLOR_ORDER>(leds, WS2812_NUM_LEDS)
      .setCorrection(TypicalLEDStrip);

  delay(1000);
  pinMode(EN_PIN, OUTPUT);
  analogWrite(EN_PIN, 0);

  setup_i2s();

  delay(500);
  updateLeds(LED_IDLE);
}

void loop() {
  size_t bytesIn = 0;
  esp_err_t result =
      i2s_read(I2S_PORT, sBuffer, sizeof(sBuffer), &bytesIn, portMAX_DELAY);

  if (result != ESP_OK || bytesIn != sizeof(sBuffer))
    return;

  float samples[N];
  for (size_t i = 0; i < N; ++i)
    samples[i] = sBuffer[i] / 65536.0f; // 16-bit sample units

  const float drive = beatDriver.process(samples);
  analogWrite(EN_PIN, static_cast<int>(drive * 255));

  static uint8_t blocks = 0;
  if (++blocks < BLOCKS_PER_REPORT)
    return;
  blocks = 0;

  updateLeds(LED_IDLE + drive * (LED_PEAK - LED_IDLE));
  Serial.printf("level:%.1f,baseline:%.1f,drive:%.2f\n", beatDriver.level(),
                beatDriver.baseline(), drive);
}
