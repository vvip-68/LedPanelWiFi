
#include "led_lines.h"

// Постоянные буферы оверлеев и их ёмкость
static int16_t overlayTextCapacity = 0;
static int16_t overlayClockCapacity = 0;
static int16_t overlayTemperatureCapacity = 0;
static int16_t overlayCalendarCapacity = 0;

// Состояние сохранения оверлеев
static bool overlayTextSaved = false;
static bool overlayClockSaved = false;
static bool overlayTemperatureSaved = false;
static bool overlayCalendarSaved = false;

// Выделение или увеличение буфера оверлея при необходимости.
// Уже выделенная память повторно используется без new[] / delete[].
static bool ensureOverlayBuffer(CRGB *&buffer, int16_t &capacity, int16_t required) {
  if (required <= 0) return false;
  if (buffer != nullptr && capacity >= required) return true;

  CRGB *newBuffer = new CRGB[required];
  if (newBuffer == nullptr) return false;

  delete[] buffer;
  buffer = newBuffer;
  capacity = required;

  return true;
}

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
  int32_t freeMemory1 = ESP.getFreeHeap();

  if (leds != nullptr) {
    delete[] leds;
    leds = nullptr;
  }

  // После освобождения массива leds сохранённые области оверлеев больше неактуальны
  overlayTextSaved = false;
  overlayClockSaved = false;
  overlayTemperatureSaved = false;
  overlayCalendarSaved = false;

  int32_t freeMemory2 = ESP.getFreeHeap();
  printMemoryDiff(freeMemory1, freeMemory2, F("Освобождение памяти для LEDS: "));
}

// Сохранить область экрана поверх которой будет выведена бегущая строка
void saveTextOverlay() {
  if (leds == nullptr) return;

  // Сохранять только если еще не было сохранения ранее
  if (overlayTextSaved) return;

  // Высота блока бегущей строки и позиция вывода по Y с учетом диакритических символов вычислена ранее в вызове calcTextRectangle()
  // Y считается от низа матрицы
  int16_t overlaySize = (text_overlay_high - text_overlay_low + 1) * pWIDTH;
  if (!ensureOverlayBuffer(overlayText, overlayTextCapacity, overlaySize)) return;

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

  overlayTextSaved = true;
}

// Сохранить область экрана поверх которой будут выведены часы
void saveClockOverlay() {
  if (leds == nullptr) return;

  // Сохранять только если еще не было сохранения ранее
  if (overlayClockSaved) return;

  // Ширина и Высота блока вывода часов и позиция по X,Y вычислена ранее в вызове calcClockRectangle()
  // X считается от левого края, Y считается от низа матрицы

  int16_t overlaySize = clockW * clockH;
  if (!ensureOverlayBuffer(overlayClock, overlayClockCapacity, overlaySize)) return;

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

  overlayClockSaved = true;
}

#if (USE_WEATHER == 1)

// Сохранить область экрана поверх которой будет выведена температура
void saveTemperatureOverlay() {
  if (leds == nullptr) return;

  // Сохранять только если еще не было сохранения ранее
  if (overlayTemperatureSaved) return;

  // Ширина и Высота блока вывода температуры и позиция по X,Y вычислена ранее в вызове calcTemperatureRectangle()
  // X считается от левого края, Y считается от низа матрицы

  int16_t overlaySize = temperatureW * temperatureH;
  if (!ensureOverlayBuffer(overlayTemperature, overlayTemperatureCapacity, overlaySize)) return;

  int16_t thisLED = 0;
  for (uint8_t i = 0; i < temperatureW; i++) {
    for (uint8_t j = 0; j < temperatureH; j++) {
      int16_t pn = getPixelNumber(wrapX(temperatureX + i), temperatureY + j);
      if (pn >= 0 && pn < NUM_LEDS) {
        overlayTemperature[thisLED] = leds[pn];
      }
      thisLED++;
    }
  }

  overlayTemperatureSaved = true;
}

#endif

// Сохранить область экрана поверх которой будет выведен календарь
void saveCalendarOverlay() {
  if (leds == nullptr) return;

  // Сохранять только если еще не было сохранения ранее
  if (overlayCalendarSaved) return;

  // Ширина и Высота блока вывода календаря и позиция по X,Y вычислена ранее
  // X считается от левого края, Y считается от низа матрицы

  int16_t overlaySize = calendarW * calendarH;
  if (!ensureOverlayBuffer(overlayCalendar, overlayCalendarCapacity, overlaySize)) return;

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

  overlayCalendarSaved = true;
}

// Восстановить область экрана поверх которой была выведена бегущая строка
void restoreTextOverlay() {
  // Если сохранение не выполнялось или буфер недоступен - восстанавливать нечего
  if (!overlayTextSaved || overlayText == nullptr) return;

  if (leds == nullptr) {
    overlayTextSaved = false;
    return;
  }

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

  // Буфер сохраняется для повторного использования
  overlayTextSaved = false;
}

// Восстановить область экрана поверх которой были выведены часы
void restoreClockOverlay() {
  // Если сохранение не выполнялось или буфер недоступен - восстанавливать нечего
  if (!overlayClockSaved || overlayClock == nullptr) return;

  if (leds == nullptr) {
    overlayClockSaved = false;
    return;
  }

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

  // Буфер сохраняется для повторного использования
  overlayClockSaved = false;
}

// Восстановить область экрана поверх которой была выведена температура
#if (USE_WEATHER == 1)

void restoreTemperatureOverlay() {
  // Если сохранение не выполнялось или буфер недоступен - восстанавливать нечего
  if (!overlayTemperatureSaved || overlayTemperature == nullptr) return;

  if (leds == nullptr) {
    overlayTemperatureSaved = false;
    return;
  }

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

  // Буфер сохраняется для повторного использования
  overlayTemperatureSaved = false;
}

#endif

// Восстановить область экрана поверх которой был выведен календарь
void restoreCalendarOverlay() {
  // Если сохранение не выполнялось или буфер недоступен - восстанавливать нечего
  if (!overlayCalendarSaved || overlayCalendar == nullptr) return;

  if (leds == nullptr) {
    overlayCalendarSaved = false;
    return;
  }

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

  // Буфер сохраняется для повторного использования
  overlayCalendarSaved = false;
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
