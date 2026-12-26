#include "PwmOutput.h"

#include <Arduino.h>

uint32_t PwmOutput::dutyFor(uint16_t us) const {
  const uint64_t fullScale = 1ULL << bits_;
  return static_cast<uint32_t>((fullScale * us * hz_) / 1000000ULL);
}

void PwmOutput::begin(int pin, uint8_t channel, uint32_t hz, uint8_t bits,
                      uint16_t initialUs) {
  channel_ = channel;
  hz_ = hz;
  bits_ = bits;
  ledcSetup(channel_, hz_, bits_);
  ledcWrite(channel_, dutyFor(initialUs));
  ledcAttachPin(pin, channel_);
  ledcWrite(channel_, dutyFor(initialUs));
  ready_ = true;
}

void PwmOutput::writeUs(uint16_t us) {
  if (ready_) ledcWrite(channel_, dutyFor(us));
}
