#include "PowerManager.h"

#include <Arduino.h>
#include <esp_system.h>

void PowerManager::begin(bool monitorEnabled, int adcPin, float dividerRatio,
                         float lowVolts) {
  enabled_ = monitorEnabled;
  pin_ = adcPin;
  ratio_ = dividerRatio;
  lowVolts_ = lowVolts;

  const esp_reset_reason_t reason = esp_reset_reason();
  if (reason == ESP_RST_BROWNOUT) {
    Serial.println("[PWR] last reset: BROWNOUT - check the ESP32 supply");
  } else if (reason == ESP_RST_TASK_WDT || reason == ESP_RST_INT_WDT ||
             reason == ESP_RST_WDT) {
    Serial.println("[PWR] last reset: WATCHDOG");
  } else if (reason == ESP_RST_PANIC) {
    Serial.println("[PWR] last reset: CRASH");
  }
}

void PowerManager::update(uint32_t nowMs) {
  if (!enabled_ || nowMs - lastSampleMs_ < 500) return;
  lastSampleMs_ = nowMs;
  const float v = analogReadMilliVolts(pin_) / 1000.0f * ratio_;
  volts_ = volts_ <= 0.0f ? v : 0.8f * volts_ + 0.2f * v;
  const bool low = volts_ < lowVolts_;
  if (low && !low_) Serial.printf("[PWR] battery low: %.2f V\n", volts_);
  low_ = low;
}
