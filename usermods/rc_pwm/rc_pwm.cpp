#include "wled.h"

namespace {

constexpr uint8_t RC_PWM_PIN = 14;              // ESP8266 GPIO14 (D5)
constexpr uint16_t RC_PWM_MIN_US = 900;
constexpr uint16_t RC_PWM_MAX_US = 2100;
constexpr uint32_t RC_SIGNAL_TIMEOUT_US = 500000;
constexpr uint8_t RC_POSITION_CONFIRM_PULSES = 3;
constexpr uint8_t RC_FAILSAFE_PRESET = 1;

static volatile uint32_t rcPwmRiseTimeUs = 0;
static volatile uint32_t rcPwmLastPulseUs = 0;
static volatile uint16_t rcPwmWidthUs = 0;

/* Capture valid servo PWM pulses; WLED work stays in the main loop. */
static void IRAM_ATTR rcPwmInterrupt() {
  const uint32_t nowUs = micros();
  if (digitalRead(RC_PWM_PIN)) {
    rcPwmRiseTimeUs = nowUs;
    return;
  }

  const uint32_t riseTimeUs = rcPwmRiseTimeUs;
  if (riseTimeUs == 0) return;

  const uint32_t widthUs = nowUs - riseTimeUs;
  if (widthUs >= RC_PWM_MIN_US && widthUs <= RC_PWM_MAX_US) {
    rcPwmWidthUs = static_cast<uint16_t>(widthUs);
    rcPwmLastPulseUs = nowUs;
  }
}

}

class RcPwmUsermod : public Usermod {
private:
  uint32_t lastProcessedPulseUs = 0;
  uint8_t candidatePosition = 0;
  uint8_t candidatePulseCount = 0;
  int8_t activePosition = -1;
  bool signalLost = true;
  bool pinReady = false;
  bool initDone = false;

  /* Convert the five switch bands into preset IDs 1 through 5. */
  static uint8_t getPosition(uint16_t pulseWidthUs) {
    if (pulseWidthUs < 1200) return 1;
    if (pulseWidthUs < 1400) return 2;
    if (pulseWidthUs < 1600) return 3;
    if (pulseWidthUs < 1800) return 4;
    return 5;
  }

  /* Apply a preset only when the selected position changes. */
  void selectPosition(uint8_t position) {
    if (position < 1 || position > 5 || activePosition == static_cast<int8_t>(position)) return;
    activePosition = static_cast<int8_t>(position);
    applyPreset(position, CALL_MODE_BUTTON_PRESET);
  }

public:
  /* Reserve GPIO14 and attach the pulse-capture interrupt. */
  void setup() override {
    if (!PinManager::allocatePin(RC_PWM_PIN, false, PinOwner::UM_Unspecified)) {
      DEBUG_PRINTLN(F("RC PWM: GPIO14 is unavailable."));
      initDone = true;
      return;
    }

    pinMode(RC_PWM_PIN, INPUT);
    rcPwmRiseTimeUs = 0;
    rcPwmLastPulseUs = micros();
    rcPwmWidthUs = 0;
    attachInterrupt(digitalPinToInterrupt(RC_PWM_PIN), rcPwmInterrupt, CHANGE);
    pinReady = true;
    initDone = true;
    DEBUG_PRINTLN(F("RC PWM: GPIO14 input ready."));
  }

  /* Debounce each distinct receiver pulse and handle signal loss. */
  void loop() override {
    if (!initDone || strip.isUpdating()) return;
    if (!pinReady) {
      selectPosition(RC_FAILSAFE_PRESET);
      return;
    }

    uint32_t pulseTimeUs;
    uint16_t pulseWidthUs;
    noInterrupts();
    pulseTimeUs = rcPwmLastPulseUs;
    pulseWidthUs = rcPwmWidthUs;
    interrupts();

    const uint32_t nowUs = micros();
    if (nowUs - pulseTimeUs >= RC_SIGNAL_TIMEOUT_US) {
      if (!signalLost) DEBUG_PRINTLN(F("RC PWM: signal lost; selecting failsafe preset."));
      signalLost = true;
      candidatePulseCount = 0;
      selectPosition(RC_FAILSAFE_PRESET);
      return;
    }

    signalLost = false;
    if (pulseTimeUs == lastProcessedPulseUs || pulseWidthUs < RC_PWM_MIN_US || pulseWidthUs > RC_PWM_MAX_US) return;
    lastProcessedPulseUs = pulseTimeUs;

    const uint8_t position = getPosition(pulseWidthUs);
    if (position == candidatePosition) {
      if (candidatePulseCount < RC_POSITION_CONFIRM_PULSES) candidatePulseCount++;
    } else {
      candidatePosition = position;
      candidatePulseCount = 1;
    }

    if (candidatePulseCount >= RC_POSITION_CONFIRM_PULSES) selectPosition(position);
  }
};

static RcPwmUsermod rcPwmUsermod;
REGISTER_USERMOD(rcPwmUsermod);
