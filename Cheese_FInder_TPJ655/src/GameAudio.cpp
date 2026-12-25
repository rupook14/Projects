#include <Arduino.h>
#include <atomic>
#include <driver/i2s.h>
#include "GameAudio.h"

namespace {
#include "Clips.inc"
struct Clip { const uint8_t* data; size_t length; };
const Clip clips[] = {{move, sizeof(move)}, {tile, sizeof(tile)},
                      {cheese, sizeof(cheese)}, {trap, sizeof(trap)},
                      {over, sizeof(over)}};
constexpr int potPin = 33;
constexpr int sampleRate = 16000;
QueueHandle_t requests;
std::atomic<int> dashboardVolume{100};

void audioTask(void*) {
  Clip clip = {nullptr, 0};
  size_t pos = 0;
  for (;;) {
    Sound sound;
    if (xQueueReceive(requests, &sound, 0) == pdTRUE) {
      clip = clips[static_cast<unsigned>(sound)];
      pos = 0;
    }
    int pot = analogRead(potPin);
    float level = max(0, pot - 80) / 4015.0f;
    const int knobAmplitude = pot <= 80 ? 0 : 1 + lroundf(63 * level * level);
    const int amplitude = knobAmplitude * dashboardVolume.load(std::memory_order_relaxed) / 100;
    // Each stereo frame contains the same value. GPIO25 uses the right DAC.
    uint16_t frames[128 * 2];
    for (int i = 0; i < 128; ++i) {
      int sample = pos < clip.length ? int(clip.data[pos++]) - 128 : 0;
      // Odd amplitudes use a half-step offset so even level 1 is audible.
      int output = 128 + floorf(sample * amplitude / 255.0f +
                                (amplitude % 2 ? 1.0f : 0.5f));
      frames[2*i] = frames[2*i+1] = output << 8;
    }
    size_t written;
    i2s_write(I2S_NUM_0, frames, sizeof(frames), &written, portMAX_DELAY);

  }
}
}

bool setupGameAudio() {
  pinMode(potPin, INPUT);
  analogReadResolution(12);
  i2s_config_t cfg = {};
  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_DAC_BUILT_IN);
  cfg.sample_rate = sampleRate;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  cfg.communication_format = I2S_COMM_FORMAT_STAND_MSB;
  cfg.dma_buf_count = 4;
  cfg.dma_buf_len = 128;
  if (i2s_driver_install(I2S_NUM_0, &cfg, 0, nullptr) != ESP_OK) return false;
  if (i2s_set_dac_mode(I2S_DAC_CHANNEL_RIGHT_EN) == ESP_OK) {
    requests = xQueueCreate(1, sizeof(Sound));
    if (requests && xTaskCreate(audioTask, "GameAudio", 4096, nullptr, 2, nullptr) == pdPASS)
      return true;
  }
  if (requests) vQueueDelete(requests);
  requests = nullptr;
  i2s_driver_uninstall(I2S_NUM_0);
  return false;
}

void playSound(Sound sound) {
  if (requests) xQueueOverwrite(requests, &sound);
}

void SetDashboardVolume(int percent) {
  dashboardVolume.store(percent, std::memory_order_relaxed);
}

int GetDashboardVolume() {
  return dashboardVolume.load(std::memory_order_relaxed);
}
