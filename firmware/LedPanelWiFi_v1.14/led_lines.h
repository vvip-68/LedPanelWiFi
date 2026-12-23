#pragma once
// Подключать ПОСЛЕ <FastLED.h> и "a_def_hard.h" (нужны LED_CHIP и leds)

// Чтобы ограничить набор пинов, добавьте в a_def_hard.h:
// define LED_PIN_ENABLED(p) ((p) == 2 || (p) == 4 || (p) == 5)

// Если LED_PIN_ENABLED не задан, разрешены все пины платы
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

// Поддерживается ли пин выбранной платой - знает сама библиотека FastLED
template <uint8_t PIN>
struct LedPin {
#if defined(ESP8266)
  // RX (GPIO3) и TX (GPIO1) заняты Serial
  static constexpr bool usable = LED_PIN_ENABLED(PIN) && FastPin<PIN>::validpin() && PIN != 1 && PIN != 3;
#else
  static constexpr bool usable = LED_PIN_ENABLED(PIN) && FastPin<PIN>::validpin();
#endif
};

// Пин не поддерживается: FastLED.addLeds() для него не компилируется
template <uint8_t PIN, bool USABLE = LedPin<PIN>::usable>
struct LedDriver {
  static bool add(uint8_t, int16_t, int16_t) { return false; }
};

// Пин поддерживается: выбираем порядок цветов
template <uint8_t PIN>
struct LedDriver<PIN, true> {
  template <EOrder ORDER>
  static void addOrder(int16_t start, int16_t count) {
    FastLED.addLeds<LED_CHIP, PIN, ORDER>(leds, start, count).setCorrection(TypicalLEDStrip);
  }

  static bool add(uint8_t rgb, int16_t start, int16_t count) {
    switch (rgb) {
      case 1:  addOrder<RGB>(start, count); break;
      case 2:  addOrder<RBG>(start, count); break;
      case 3:  addOrder<GBR>(start, count); break;
      case 4:  addOrder<BRG>(start, count); break;
      case 5:  addOrder<BGR>(start, count); break;
      default: addOrder<GRB>(start, count); break;
    }
    return true;
  }
};

// Перебор номеров GPIO 0..48 на этапе компиляции
template <uint8_t PIN, bool END = (PIN > 48)>
struct LedPinSelector {
  static bool add(int8_t pin, uint8_t rgb, int16_t start, int16_t count) {
    if (pin == PIN) return LedDriver<PIN>::add(rgb, start, count);
    return LedPinSelector<PIN + 1>::add(pin, rgb, start, count);
  }
};

template <uint8_t PIN>
struct LedPinSelector<PIN, true> {
  static bool add(int8_t, uint8_t, int16_t, int16_t) { return false; }
};

inline bool addLedLine(int8_t pin, uint8_t rgb, int16_t start, int16_t count) {
  return LedPinSelector<0>::add(pin, rgb, start, count);
}
