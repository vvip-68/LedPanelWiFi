#pragma once
#include <FastLED.h>
// Подключать ПОСЛЕ "a_def_hard.h" (нужен LED_CHIP).
// Глобальная leds здесь не используется: массив передаётся параметром.

// Чтобы ограничить набор пинов, добавьте в a_def_hard.h:
// #define LED_PIN_ENABLED(p) ((p) == 2 || (p) == 4 || (p) == 5)

#ifndef LED_PIN_ENABLED
  #if CONFIG_IDF_TARGET_ESP32
    // Только классический ESP32, без GPIO1/3 (Serial)
    #define LED_PIN_ENABLED(p) \
      ((p) == 2 || (p) == 4 || (p) == 5 || \
       ((p) >= 12 && (p) <= 19) || \
       ((p) >= 21 && (p) <= 23) || \
       ((p) >= 25 && (p) <= 27) || \
       (p) == 32 || (p) == 33)
  #else
    // Остальные платы: всё, что разрешает FastLED
    #define LED_PIN_ENABLED(p) true
  #endif
#endif

template <uint8_t PIN>
struct LedPin {
#if defined(ESP8266)
  // RX (GPIO3) и TX (GPIO1) заняты Serial
  static constexpr bool usable = LED_PIN_ENABLED(PIN) && FastPin<PIN>::validpin() && PIN != 1 && PIN != 3;
#else
  static constexpr bool usable = LED_PIN_ENABLED(PIN) && FastPin<PIN>::validpin();
#endif
};

// Пин не поддерживается
template <uint8_t PIN, bool USABLE = LedPin<PIN>::usable>
struct LedDriver {
  static bool add(CRGB *, uint8_t, int16_t, int16_t) { return false; }
};

// Пин поддерживается: выбираем порядок цветов
template <uint8_t PIN>
struct LedDriver<PIN, true> {
  template <EOrder ORDER>
  static void addOrder(CRGB *data, int16_t start, int16_t count) {
    FastLED.addLeds<LED_CHIP, PIN, ORDER>(data, start, count).setCorrection(TypicalLEDStrip);
  }

  static bool add(CRGB *data, uint8_t rgb, int16_t start, int16_t count) {
    switch (rgb) {
      case 1:  addOrder<RGB>(data, start, count); break;
      case 2:  addOrder<RBG>(data, start, count); break;
      case 3:  addOrder<GBR>(data, start, count); break;
      case 4:  addOrder<BRG>(data, start, count); break;
      case 5:  addOrder<BGR>(data, start, count); break;
      default: addOrder<GRB>(data, start, count); break;
    }
    return true;
  }
};

// Перебор номеров GPIO 0..48 на этапе компиляции
template <uint8_t PIN, bool END = (PIN > 48)>
struct LedPinSelector {
  static bool add(CRGB *data, int8_t pin, uint8_t rgb, int16_t start, int16_t count) {
    if (pin == PIN) return LedDriver<PIN>::add(data, rgb, start, count);
    return LedPinSelector<PIN + 1>::add(data, pin, rgb, start, count);
  }
};

template <uint8_t PIN>
struct LedPinSelector<PIN, true> {
  static bool add(CRGB *, int8_t, uint8_t, int16_t, int16_t) { return false; }
};

inline bool addLedLine(CRGB *data, int8_t pin, uint8_t rgb, int16_t start, int16_t count) {
  return LedPinSelector<0>::add(data, pin, rgb, start, count);
}