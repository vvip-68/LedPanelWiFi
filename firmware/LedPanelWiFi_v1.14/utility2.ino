#include "led_lines.h"

// Выделение массива leds[] и добавление линий в FastLED. Возвращает true, если массив выделен
// и хотя бы одна линия добавлена (результат дублируется в ledsAllocated): при false эффекты
// не запускаются (см. process()), но обработка команд Web/USB продолжает работать
bool allocateLeds() {
  if (leds != nullptr) {
    freeLeds();
  }
  ledsAllocated = false;

  // AI: массив leds[] выделяется с одним дополнительным элементом - служебным слотом leds[NUM_LEDS]:
  // в него попадают записи по координатам без диода (getPixelNumber() == -1 -> XY() возвращает NUM_LEDS),
  // например при размытии blur2d(); на матрицу этот элемент не выводится (FastLED получает NUM_LEDS диодов)
  int32_t freeMemory1 = ESP.getFreeHeap();
  int32_t requireMemory = (int32_t)((NUM_LEDS + 1) * sizeof(CRGB));

  if (freeMemory1 < requireMemory) {
    DEBUG(F("Недостаточно памяти для LEDS: нужно "));
    DEBUG(requireMemory);
    DEBUG(F(" байт, есть "));
    DEBUG(freeMemory1);
    DEBUGLN(F(" байт"));
    printMemoryDiff(freeMemory1, ESP.getFreeHeap(), F("Выделение памяти для LEDS   : "));
    return false;
  }

  leds = new CRGB[NUM_LEDS + 1];
  if (leds == nullptr) { // защита от фрагментации heap
    DEBUGLN(F("new CRGB[] вернул nullptr"));
    printMemoryDiff(freeMemory1, ESP.getFreeHeap(), F("Выделение памяти для LEDS   : "));
    return false;
  }

  // Максимальная частота вывода на ленту - 40 Гц
  FastLED.setMaxRefreshRate(40, true);

  uint8_t lines_ok = 0;   // количество линий, реально добавленных в FastLED
  for (int i = 1; i <= 4; i++) {
    if (!getLedLineUsage(i)) continue;

    int8_t  led_pin   = getLedLinePin(i);
    int16_t led_start = getLedLineStartIndex(i);
    int16_t led_count = getLedLineLength(i);

    if (led_pin < 0 || led_start < 0 || led_start >= NUM_LEDS) continue;
    if (led_start + led_count > NUM_LEDS) led_count = NUM_LEDS - led_start;
    if (led_count <= 0) continue;

    if (addLedLine(leds, led_pin, getLedLineRGB(i), led_start, led_count)) {
      lines_ok++;
    } else {
      DEBUG(F("Пин не поддерживается платой: GPIO"));
      DEBUGLN((int)led_pin);
    }
  }

  if (lines_ok == 0) {
    DEBUGLN(F("Ни одна линия LEDS не добавлена в FastLED - вывод на матрицу невозможен"));
  }

  ledsAllocated = (lines_ok > 0);

  int32_t freeMemory2 = ESP.getFreeHeap();
  printMemoryDiff(freeMemory1, freeMemory2, F("Выделение памяти для LEDS   : "));

  return ledsAllocated;
}

void freeLeds() {
  if (leds == nullptr) return;
  int32_t freeMemory1 = ESP.getFreeHeap();
  delete[] leds;
  leds = nullptr;
  int32_t freeMemory2 = ESP.getFreeHeap();
  printMemoryDiff(freeMemory1, freeMemory2, F("Освобождение памяти для LEDS: "));
}

// Сохранить область экрана поверх которой будет выведена бегущая строка
void saveTextOverlay() {
  // Сохранять только если еще не было сохранения ранее - указатель на буфер оверлея пуст
  if (overlayText != nullptr) return;

  // Высота блока бегущей строки и позиция вывода по Y с учетом диакритических символов вычислена ранее в вызове calcTextRectangle()
  // Y считается от низа матрицы
  int16_t overlaySize = (text_overlay_high - text_overlay_low + 1) * pWIDTH;
  overlayText = new CRGB[overlaySize];
  if (overlayText == nullptr) return;

  // Ширина вывода текста бегущей строки - вся ширина матрицы
  // Сохранить оверлей в выделенный буфер
  int16_t thisLED = 0;
  for (uint8_t i = 0; i < pWIDTH; i++) {
    for (uint8_t j = text_overlay_low; j <= text_overlay_high; j++) {
      int16_t pn = getPixelNumber(i,j);
      if (pn >= 0 && pn < NUM_LEDS) {
        overlayText[thisLED] = leds[pn];
      }
      thisLED++;
    }
  }
}

// Сохранить область экрана поверх которой будут выведены часы
void saveClockOverlay() {

  // Сохранять только если еще не было сохранения ранее - указатель на буфер оверлея пуст
  if (overlayClock != nullptr) return;

  // Ширина и Высота блока вывода часов и позиция по X,Y вычислена ранее в вызове calcClockRectangle()
  // X считается от левого края, Y считается от низа матрицы

  int16_t overlaySize = clockW * clockH;
  overlayClock = new CRGB[overlaySize];
  if (overlayClock == nullptr) return;

  int16_t thisLED = 0;
  for (uint8_t i = 0; i < clockW; i++) {
    for (uint8_t j = 0; j < clockH; j++) {
      int16_t pn = getPixelNumber(wrapX(clockX + i), clockY + j);
      if (pn >= 0 && pn < NUM_LEDS) {
        overlayClock[thisLED] = leds[pn];
      }
      thisLED++;
    }
  }

}

#if (USE_WEATHER == 1)

// Сохранить область экрана поверх которой будет выведена температура
void saveTemperatureOverlay() {
  // Сохранять только если еще не было сохранения ранее - указатель на буфер оверлея пуст
  if (overlayTemperature != nullptr) return;

  // Ширина и Высота блока вывода температуры и позиция по X,Y вычислена ранее в вызове calcTemperatureRectangle()
  // X считается от левого края, Y считается от низа матрицы

  int16_t overlaySize = temperatureW * temperatureH;
  overlayTemperature = new CRGB[overlaySize];
  if (overlayTemperature == nullptr) return;

  int16_t thisLED = 0;
  for (uint8_t i = 0; i < temperatureW; i++) {
    for (uint8_t j = 0; j <  temperatureH; j++) {
      int16_t pn = getPixelNumber(wrapX(temperatureX + i), temperatureY + j);
      if (pn >= 0 && pn < NUM_LEDS) {
        overlayTemperature[thisLED] = leds[pn];
      }
      thisLED++;
    }
  }
}

#endif

// Сохранить область экрана поверх которой будет выведен календарь
void saveCalendarOverlay() {
  // Сохранять только если еще не было сохранения ранее - указатель на буфер оверлея пуст
  if (overlayCalendar != nullptr) return;
  // Ширина и Высота блока вывода температуры и позиция по X,Y вычислена ранее в вызове calcTemperatureRectangle()
  // X считается от левого края, Y считается от низа матрицы

  int16_t overlaySize = calendarW * calendarH;
  overlayCalendar = new CRGB[overlaySize];
  if (overlayCalendar == nullptr) return;

  int16_t thisLED = 0;
  for (uint8_t i = 0; i < calendarW; i++) {
    for (uint8_t j = 0; j < calendarH; j++) {
      int16_t pn = getPixelNumber(wrapX(calendarX + i), calendarY + j);
      if (pn >= 0 && pn < NUM_LEDS) {
        overlayCalendar[thisLED] = leds[pn];
      }
      thisLED++;
    }
  }
}

// Восстановить область экрана поверх которой была выведена бегущая строка
void restoreTextOverlay() {
  // Если указатель не указывает на буфер - восстанавливать нечего
  if (overlayText == nullptr) return;

  int16_t thisLED = 0;
  for (uint8_t i = 0; i < pWIDTH; i++) {
    for (uint8_t j = text_overlay_low; j <= text_overlay_high; j++) {
      int16_t pn = getPixelNumber(i,j);
      if (pn >= 0 && pn < NUM_LEDS) {
        leds[pn] = overlayText[thisLED];
      }
      thisLED++;
    }
  }

  delete[] overlayText;
  overlayText = nullptr;
}

// Восстановить область экрана поверх которой были выведены часы
void restoreClockOverlay() {

  // Если указатель не указывает на буфер - восстанавливать нечего
  if (overlayClock == nullptr) return;

  int16_t thisLED = 0;
  for (uint8_t i = 0; i < clockW; i++) {
    for (uint8_t j = 0; j < clockH; j++) {
      int16_t pn = getPixelNumber(wrapX(clockX + i), clockY + j);
      if (pn >= 0 && pn < NUM_LEDS) {
        leds[pn] = overlayClock[thisLED];
      }
      thisLED++;
    }
  }

  delete[] overlayClock;
  overlayClock = nullptr;

}

// Восстановить область экрана поверх которой была выведена температура
#if (USE_WEATHER == 1)

void restoreTemperatureOverlay() {
  // Если указатель не указывает на буфер - восстанавливать нечего
  if (overlayTemperature == nullptr) return;

  int16_t thisLED = 0;
  for (uint8_t i = 0; i < temperatureW; i++) {
    for (uint8_t j = 0; j < temperatureH; j++) {
      int16_t pn = getPixelNumber(wrapX(temperatureX + i), temperatureY + j);
      if (pn >= 0 && pn < NUM_LEDS) {
        leds[pn] = overlayTemperature[thisLED];
      }
      thisLED++;
    }
  }

  delete[] overlayTemperature;
  overlayTemperature = nullptr;
}

#endif

// Восстановить область экрана поверх которой был выведен календарь
void restoreCalendarOverlay() {
  // Если указатель не указывает на буфер - восстанавливать нечего
  if (overlayCalendar == nullptr) return;

  int16_t thisLED = 0;
  for (uint8_t i = 0; i < calendarW; i++) {
    for (uint8_t j = 0; j < calendarH; j++) {
      int16_t pn = getPixelNumber(wrapX(calendarX + i), calendarY + j);
      if (pn >= 0 && pn < NUM_LEDS) {
        leds[pn] = overlayCalendar[thisLED];
      }
      thisLED++;
    }
  }

  delete[] overlayCalendar;
  overlayCalendar = nullptr;
}

String getColorOrderName(int8_t rgb_idx) {
  switch (rgb_idx) {
    case 1:  return F("RGB");
    case 2:  return F("RBG");
    case 3:  return F("GBR");
    case 4:  return F("BRG");
    case 5:  return F("BGR");
    default: return F("GRB");
  }
}
