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

// Проверка валидности пина с обращением к FastPin<PIN>::validpin()
// только для пинов, прошедших фильтр платы.
template <uint8_t PIN, bool ALLOW_FASTPIN>
struct FastPinCheck {
  static constexpr bool value = false;
};

template <uint8_t PIN>
struct FastPinCheck<PIN, true> {
  // Вызывается только для разрешённых пинов, чтобы не ловить private/static_assert.
  static constexpr bool value = FastPin<PIN>::validpin();
};

template <uint8_t PIN>
struct LedPin {
#if defined(ESP8266)
  // Доступны GPIO 0, 2, 4, 5, 12..16 (D0..D8)
  // 1, 3 - Serial; 6..11 - флеш-память
  static constexpr bool board_pin =
      PIN == 0 || PIN == 2 || PIN == 4 || PIN == 5 || (PIN >= 12 && PIN <= 16);
  static constexpr bool can_check = LED_PIN_ENABLED(PIN) && board_pin;
#else
  static constexpr bool can_check = LED_PIN_ENABLED(PIN);
#endif

  // Итоговая пригодность пина с проверкой через FastLED validpin().
  static constexpr bool usable = FastPinCheck<PIN, can_check>::value;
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