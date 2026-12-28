// Спецификация протокола E1.31 - https://tsp.esta.org/tsp/documents/docs/ANSI_E1-31-2018.pdf
#if (USE_E131 == 1)

// ---------------------------------------------------
// Инициализация протокола E1.31 для устройства в роли приемника или передатчика
// ---------------------------------------------------
void InitializeE131() {
  printWorkMode();
  if (workMode == MASTER) {
    // E1.31 пакет требует уникальный идентификатор передающего устройства - сформировать его из MAC адреса и ChipId
    memset(e131_cid, '\0', 16);
    uint8_t mac[6];
    WiFi.macAddress(mac);
    memmove(&e131_cid[10], mac, 6);
    #if defined(ESP8266)
      uint8_t raw[4];
      uint32_t num;
      num = htonl(ESP.getChipId());
      (uint32_t&)raw = num;
      memmove(&e131_cid[6], raw, 4);
      num = htonl(ESP.getFlashChipId());
      (uint32_t&)raw = num;
      memmove(&e131_cid[2], raw, 4);
    #elif defined(ESP32)
      uint64_t num = ESP.getEfuseMac();
      uint8_t raw[8];
      (uint64_t&)raw = num;
      memmove(&e131_cid[2], raw, 8);
    #endif
    // Инициализировать передатчик E1.31 пакетов
    e131 = new ESPAsyncE131();
    if (!e131) {
      DEBUGLN(F("Ошибка запуска вещателя E1.31 потока"));
      DisposeE131();
      return;
    }
    e131_packet = e131->createPacket(host_name.c_str(), e131_cid);
    if (!e131_packet) {
      DEBUGLN(F("Ошибка запуска вещателя E1.31 потока"));
      DisposeE131();
      return;
    }
  } else
  if (workMode == SLAVE) {
    // Поддерживается до MAX_UNIVERCE_COUNT = 12 вселенных. Одна группа синхронизации - 12 вселенных, т.е Группа 0 - 1..12 вселенная, Группа 1 - 13..25 вселенные и т.д.
    // 12 вселенных по 170 диодов = 2040 диодов
    START_UNIVERSE = (syncGroup * MAX_UNIVERCE_COUNT) + 1;
    // ------------
    // Одна вселенная содержит данные 170 RGB светодиодов - используется 170*3 = 510 каналов из доступных по спецификации E1.31 DMX 512 каналов на вселенную.
    UNIVERSE_COUNT = NUM_LEDS / 170;
    if ((NUM_LEDS % 170) > 0) UNIVERSE_COUNT++;
    if (UNIVERSE_COUNT > MAX_UNIVERCE_COUNT) UNIVERSE_COUNT = MAX_UNIVERCE_COUNT;
    // На маленькую матрицу может приходить картинка с большой, поэтому инициализировать слушатель нужно на максимально поддерживаемое
    // количество вселенных в одной группе
    UNIVERSE_COUNT = MAX_UNIVERCE_COUNT; // !!!
    // ------------
    END_UNIVERSE = START_UNIVERSE + UNIVERSE_COUNT - 1;

    last_fps_time = millis();

    // Считываем из EEPROM параметры viewport на который будет выполняться трансляция с МАСТЕРА
    loadSyncViewport();

    // Инициализировать слушатель E1.31 пакетов
    // AI: кольцо приёма - по одному буферу 638 Б на вселенную (12 вселенных = ~7.7 КБ). На ESP8266 свободной
    // кучи мало (с приёмом потока ~11-13 КБ) и её не хватает на параллельные запросы Web-интерфейса (OOM и
    // перезагрузка), поэтому на ESP8266 буферов кольца меньше, чем вселенных: слушаем по-прежнему до
    // MAX_UNIVERCE_COUNT вселенных (IGMP), а при задержках loop часть пакетов потока теряется - кадр
    // обновляется на следующем цикле приёма.
    #if defined(ESP8266)
      uint8_t ringBuffers(E131_RING_BUFFERS_ESP8266);
    #else
      uint8_t ringBuffers(UNIVERSE_COUNT);
    #endif
    e131 = new ESPAsyncE131(ringBuffers);
    if (!(e131 && e131->begin(E131_MULTICAST, START_UNIVERSE, UNIVERSE_COUNT))) {  // Listen via Multicast
      DEBUGLN(F("Ошибка запуска слушателя потока E1.31"));
      DisposeE131();
      return;
    }
    e131_packet = e131->createPacket(host_name.c_str(), e131_cid);
    if (!e131_packet) {
      DEBUGLN(F("Ошибка запуска слушателя потока E1.31"));
      DisposeE131();
      return;
    }

    flag_1 = false;
    flag_2 = false;
    e131_wait_command = syncMode == COMMAND;
  }
}

// ---------------------------------------------------
// Отключение протокола E1.31 с освобождением ресурсов
// ---------------------------------------------------
void DisposeE131() {
  if (e131_packet) {
    delete e131_packet;
    e131_packet = NULL;
  }
  if (e131) {
    delete e131;
    e131 = NULL;
    if (workMode == MASTER) {
      DEBUGLN(F("Вещатель потока E1.31 остановлен."));
    } else if (workMode == SLAVE) {
      DEBUGLN(F("Слушатель потока E1.31 остановлен."));
    }
  }
  e131_wait_command = false;
}

// ---------------------------------------------------
// Печать отладочной информации - структуры и содержимого пакета E1.31
// ---------------------------------------------------
void printE131packet(e131_packet_t *packet) {
  int16_t val;
  DEBUGLN(DELIM_LINE);
  // Root Layer
  DEBUG(F("preamble_size="));         DEBUG("0x"); DEBUGLN(IntToHex(htons(packet->preamble_size),4));
  DEBUG(F("postamble_size="));        DEBUG("0x"); DEBUGLN(IntToHex(htons(packet->postamble_size),4));
  DEBUG(F("acn_id="));                for(uint8_t i=0; i<12; i++) {DEBUG("0x"); DEBUG(IntToHex(packet->acn_id[i],2)); DEBUG(", ");} DEBUGLN();
  DEBUG(F("root_flength="));          val = htons(packet->root_flength); DEBUG(val & 0x0FFF); DEBUG(", Flag="); DEBUG("0x"); DEBUGLN(IntToHex((val & 0xF000) >> 12, 2));
  DEBUG(F("root_vector="));           DEBUG("0x"); DEBUGLN(IntToHex(htonl(packet->root_vector),8));
  DEBUG(F("cid="));                   for(uint8_t i=0; i<16; i++) { DEBUG(IntToHex(packet->cid[i],2)); } DEBUGLN();
  DEBUGLN();
  // Frame Layer
  DEBUG(F("frame_flength="));         val = htons(packet->frame_flength); DEBUG(val & 0x0FFF); DEBUG(", Flag="); DEBUG("0x"); DEBUGLN(IntToHex((val & 0xF000) >> 12, 2));
  DEBUG(F("frame_vector="));          DEBUG("0x"); DEBUGLN(IntToHex(htonl(packet->frame_vector),8));
  DEBUG(F("source_name="));           DEBUG("'"); DEBUG((char*)packet->source_name); DEBUGLN("'");
  DEBUG(F("priority="));              DEBUGLN(packet->priority);
  DEBUG(F("reserved="));              DEBUGLN(packet->reserved);
  DEBUG(F("sequence_number="));       DEBUGLN(packet->sequence_number);
  DEBUG(F("options="));               DEBUGLN(packet->options);
  DEBUG(F("universe="));              DEBUGLN(htons(packet->universe));
  DEBUGLN();
  // DMP Layer
  DEBUG(F("dmp_flength="));           val = htons(packet->dmp_flength); DEBUG(val & 0x0FFF); DEBUG(", Flag="); DEBUG("0x"); DEBUGLN(IntToHex((val & 0xF000) >> 12, 2));
  DEBUG(F("dmp_vector="));            DEBUG("0x"); DEBUGLN(IntToHex(packet->dmp_vector,2));
  DEBUG(F("type="));                  DEBUG("0x"); DEBUGLN(IntToHex(packet->type,2));
  DEBUG(F("first_address="));         DEBUG("0x"); DEBUGLN(IntToHex(htons(packet->first_address),4));
  DEBUG(F("address_increment="));     DEBUG("0x"); DEBUGLN(IntToHex(htons(packet->address_increment),4));
  DEBUG(F("property_value_count="));  DEBUGLN(htons(packet->property_value_count));
  DEBUG(F("property_values="));       for(uint8_t i = 0; i < 32; i++) { DEBUG("0x"); DEBUG(IntToHex(packet->property_values[i],2)); DEBUG(", "); } DEBUGLN();
  DEBUGLN(DELIM_LINE);
}

// ---------------------------------------------------
// Отображение информации из полученного пакета E1.31 на матрицу
// ---------------------------------------------------
int cnt = 0;
bool drawE131frame(e131_packet_t *packet, eSyncModes syncMode) {
  if (leds == nullptr) return false;                     // AI: массив leds[] ещё не выделен

  uint16_t CURRENT_UNIVERSE = htons(packet->universe);
  if (CURRENT_UNIVERSE < START_UNIVERSE) return false;   // AI: вселенная вне диапазона группы - пакет пропустить

  uint16_t offset = (CURRENT_UNIVERSE - START_UNIVERSE) * 170; // if more than 170 LEDs (510 channels), client will send in next higher universe
  uint8_t *data = packet->property_values + 1;

  if (syncMode == PHYSIC) {
    if (offset >= NUM_LEDS) return false;
    // Режим вывода PHYSIC - просто передаем весь полученный массив данных на ленту
    // Порядок следования светодиодов на матрице должен соответствовать порядку следования пикселей на MASTER-устройстве
    uint16_t len = (170 + offset > NUM_LEDS) ? (NUM_LEDS - offset) * 3 : 510;
    memmove(&leds[offset], data, len);
  } else {
    // Режим вывода LOGIC - начало картинки X,Y = localX,localY; Далее по строке слева направо, затем строки сверху вниз
    // Принимаемая позиция viewport МАСТЕРА - с masterX, masterY, ширина докального viewport - localW, localH
    uint8_t w = masterWidth == 0 ? pWIDTH : masterWidth;
    uint8_t h = masterHeight == 0 ? pHEIGHT : masterHeight;
    uint16_t numLeds = (uint16_t)w * h;
    // AI: если номер вселенной выходит за размер кадра MASTER (устаревшие/некорректные размеры) - пакет пропустить,
    // иначе numLeds - offset уходит в минус и len становится ~65535 (чтение за пределы пакета)
    if (offset >= numLeds) return false;
    uint16_t len = (170 + offset > numLeds) ? (numLeds - offset) : 170;

    // AI: начальная позиция на экране МАСТЕРА; дальше двигаемся по строке без деления на каждом пикселе
    int16_t x = offset % w;                              // Позиция точки X с экрана МАСТЕРА
    int16_t y = (int16_t)h - 1 - (int16_t)(offset / w);  // Позиция точки Y с экрана МАСТЕРА

    for (uint16_t i = 0; i < len; i++) {
      // Если X,Y попадают в область трансляции - вывести точку на матрицу, если не попадает - пропустить
      if (x >= masterX && x < (masterX + localW) && y >= masterY && y < (masterY + localH)) {
        uint16_t n = i * 3;
        drawPixelXY(localX + x - masterX, localY + y - masterY, CRGB(data[n], data[n+1], data[n+2]));
      }
      if (++x == w) { x = 0; y--; }
    }
  }

  return true;
}

// ---------------------------------------------------
// Вывод информации о режиме работы устройства / использовании протокола E1.31 в монитор порта
// ---------------------------------------------------
void printWorkMode() {
  DEBUG(F("\nГрупповая синхронизация по протоколу E1.31"));
  if (workMode == STANDALONE) {
    DEBUGLN(F("\nРежим работы: АВТОНОМНЫЙ, синхронизация E1.31 отключена\n"));
  } else {
    START_UNIVERSE = (syncGroup * MAX_UNIVERCE_COUNT) + 1;
    UNIVERSE_COUNT = NUM_LEDS / 170;
    if ((NUM_LEDS % 170) > 0) UNIVERSE_COUNT++;
    if (UNIVERSE_COUNT > MAX_UNIVERCE_COUNT) UNIVERSE_COUNT = MAX_UNIVERCE_COUNT;

    // В режиме SLAVE на маленькую матрицу может приходить сигнал с большой, поэтому задействовать нужно все доступное для группы количество вселенных
    if (workMode == SLAVE) UNIVERSE_COUNT = MAX_UNIVERCE_COUNT;

    uint8_t END_UNIVERSE = START_UNIVERSE + UNIVERSE_COUNT - 1;
    IPAddress address  = IPAddress(239, 255, ((START_UNIVERSE >> 8) & 0xff), ((START_UNIVERSE >> 0) & 0xff));
    IPAddress address2 = IPAddress(239, 255, ((END_UNIVERSE >> 8) & 0xff), ((END_UNIVERSE >> 0) & 0xff));

    if (workMode == MASTER) {
      DEBUG(F("\nРежим работы: ИСТОЧНИК; Тип потока - "));
      if (syncMode == PHYSIC) {
        DEBUGLN(F("светодиоды в порядке подключения"));
      } else if (syncMode == LOGIC) {
        DEBUGLN(F("светодиоды в логическом порядке"));
      } else {
        DEBUGLN(F("команды"));
      }
    } else

    if (workMode == SLAVE) {
      DEBUG(F("\nРежим работы: ПРИЕМНИК; Тип потока - "));
      if (syncMode == PHYSIC) {
        DEBUGLN(F("светодиоды в порядке подключения"));
      } else if (syncMode == LOGIC) {
        DEBUGLN(F("светодиоды в логическом порядке"));
      } else {
        DEBUGLN(F("команды"));
      }
    }

    DEBUG(F("Группа: "));
    DEBUG(syncGroup);
    DEBUG(F(" на "));
    DEBUG(address.toString());
    DEBUG(F(" - "));
    DEBUGLN(address2.toString());
  }
}

// ---------------------------------------------------
// Отправка изображения с матрицы на устройства-получатели
// ---------------------------------------------------
void sendE131Screen() {
  if (!e131 || !e131_packet) return;
  if (!(syncMode == PHYSIC || syncMode == LOGIC)) return;

  // Ограничение количества отправок экрана в секунду слушателям
  // На некоторых режимах (вероятно) экран отправлся настолько часто, что "забивал" сеть, роутер не справлялся и
  // сеть отваливалась - компы в сети писали "нет доступа к интернету".
  // Причина - вероятная. Наблюдаем.
  // На матрице 32x16
  // - если не стаить задержку - на клиенте FPS - 90-95? сеть падает...
  // - задержка 15 мс - FPS 32-35, немного тормозит видео в Youtube на двух компах
  // - задержка 25 мс - FPS 32-27, видео в Youtube на двух компах подтормаживает, но меньше
  // - задержка 50 мс - FPS 13-15, теперь бегущая строка на матрице и эффекты идут рывками...
  if (((uint32_t)(millis() - last_sent_screen_sync)) < 15) return;
  last_sent_screen_sync = millis();

  if (syncMode == PHYSIC) {
    uint16_t cnt = 0, universe = START_UNIVERSE;
    for (uint16_t idx = 0; idx < NUM_LEDS; idx++) {
      CRGB color = leds[idx];
      e131->setRGB(e131_packet,cnt,color.r,color.g,color.b);
      cnt++;
      if (cnt == 170 || idx == NUM_LEDS-1) {
        // отправить пакет
        e131->sendPacket(e131_packet, universe, cnt);
        cnt = 0;
        universe++;
      }
    }
  } else

  if (syncMode == LOGIC) {
    // Отправить пакет с размерами MASTER-матрицы
    makeCommandPacket(CMD_DIMENSION, e131_packet);
    e131_packet->property_values[4] = pWIDTH;
    e131_packet->property_values[5] = pHEIGHT;
    e131->sendPacket(e131_packet, START_UNIVERSE, 170);
    // Отправить экран MASTER-матрицы клиентам SLAVE
    uint16_t idx = 0, cnt = 0, universe = START_UNIVERSE;
    for (int8_t y = pHEIGHT-1; y >= 0; y--) {
      for (int8_t x = 0; x < pWIDTH; x++) {
        CRGB color = getPixColorXY(x,y);
        e131->setRGB(e131_packet,cnt,color.r,color.g,color.b);
        idx++; cnt++;
        if (cnt == 170 || idx == NUM_LEDS) {
          // отправить пакет
          e131->sendPacket(e131_packet, universe, cnt);
          cnt = 0;
          universe++;
        }
      }
    }
  }

}

// ---------------------------------------------------
// Проверка, что пакет E1.31 содержит команду к исполнению
// ---------------------------------------------------
bool isCommandPacket(e131_packet_t *packet) {
  // Команда всегда приходит в universe == START_UNIVERSE
  // 1 - 0xAA  - сигнатура 1
  // 2 - 0x55  - сигнатура 2
  // 3 -       - ID команды
  // 4 и далее - параметры команды (зависит от команды)
  return packet != NULL && htons(packet->universe) == START_UNIVERSE && packet->property_values[1] == 0xAA && packet->property_values[2] == 0x55;
}

// ---------------------------------------------------
// AI: проверка допустимости размеров матрицы MASTER, принятых в пакете команды E1.31.
// Размеры не могут быть нулевыми и не могут превышать объём кадра, передаваемого потоком
// (MAX_UNIVERCE_COUNT вселенных по 170 диодов)
// ---------------------------------------------------
bool isValidMasterSize(uint8_t w, uint8_t h) {
  if (w == 0 || h == 0) return false;
  return ((uint16_t)w * h) <= (MAX_UNIVERCE_COUNT * 170);
}

// ---------------------------------------------------
// Обработать команду, полученную в пакете E1.31
// ---------------------------------------------------
void processCommandPacket(e131_packet_t *packet) {
  if (!packet) return;
  /*
   Команда содержится в каналах:
     3 -       - ID команды
     4 и далее - параметры команды (зависит от команды)

   Команды:
     Канал 3 = 0 - Вкл/выкл устройства
     Канал 4 = x - 0 - выключить 1 - включить
     ---
     Канал 3 = 1 - Установить текущую яркость
     Канал 4 = x - Значение яркости
     ---
     Канал 3 = 1 - Установить текущую яркость специальных эффектов
     Канал 4 = x - Значение яркости
     ---
     Канал 3  = 3 - Включить эффект
     Канал 4  = x - ID эффекта
     Канал 5  = x - скорость эффекта
     Канал 6  = x - контраст эффекта
     Канал 7  = x - спец.параметр №1
     Канал 8  = x - спец.параметр №2
     Канал 9  = r  - значение R от globalColor
     Канал 10 = g  - значение G от globalColor
     Канал 11 = b  - значение B от globalColor
     Канал 12 = W  - ширина матрицы Мастера
     Канал 13 = H  - высота матрицы Мастера
     ---
     Канал 3 = 4 - Включить указанный специальный эффект
     Канал 4 = x - ID специального эффекта
     ---
     Канал 3 = 5 - Включить отображение текста, переданного в параметре
     Канал 4 = x - char* null-terminated текст
     ---
     Канал 3 = 6 - Остановить отображение бегущей строки, если оно выполняется
     ---
     Канал 3 = 7 - Установить время
     Канал 4 = x - год (без века) -  20xx
     Канал 5 = x - месяц
     Канал 6 = x - день
     Канал 7 = x - часы
     Канал 8 = x - минуты
     Канал 9 = x - секунды
     ---
     Канал 3 = 8 - Установить скорость эффекта
     Канал 4 = x - скорость
     ---
     Канал 3 = 9 - Установить контрастность эффекта
     Канал 4 = x - контрастность
     ---
     Канал 3 = 10 - Установить параметр 1 эффекта
     Канал 4 = x  - значение
     ---
     Канал 3 = 11 - Установить параметр 2 эффекта
     Канал 4 = x  - значение
     ---
     Канал 3 = 12 - Установить globalColor
     Канал 4 = r  - значение R
     Канал 5 = g  - значение G
     Канал 6 = b  - значение B
     ---
     Канал 3 = 13 - Ширина и высота панели Мастера
     Канал 4 = W  - ширина
     Канал 5 = H  - высота
  */

  uint8_t cmd = packet->property_values[3];
  debugSyncCommand(cmd);

  switch (cmd) {

    // вкл/выкл устройство
    case CMD_TURNONOFF:
      set_isTurnedOff(packet->property_values[4] == 0);
      break;

    case CMD_AUXACTIVE:
      isRemoteAuxActive = packet->property_values[4] != 0;
      break;

    case CMD_ALARMING:
      isRemoteAlarm = packet->property_values[4] != 0;
      break;

    // Установить яркость
    case CMD_BRIGHTNESS:
      set_globalBrightness(packet->property_values[4]);
      break;

    // Установить яркость
    case CMD_SPCBRIGHTNESS:
      set_specialBrightness(packet->property_values[4]);
      break;

    // Установить яркость
    case CMD_CURBRIGHTNESS:
      FastLED.setBrightness(packet->property_values[4]);
      break;

    // Включить эффект
    case CMD_EFFECT:
      syncEffectSpeed    = packet->property_values[5];              // Скорость эффекта
      syncEffectContrast = packet->property_values[6];              // Контраст эффекта
      syncEffectParam1   = packet->property_values[7];              // Параметр эффекта 1
      syncEffectParam2   = packet->property_values[8];              // Параметр эффекта 2
      // AI: размеры матрицы MASTER принимаются только в допустимых пределах (иначе игнорируются)
      if (isValidMasterSize(packet->property_values[12], packet->property_values[13])) {
        masterWidth  = packet->property_values[12];
        masterHeight = packet->property_values[13];
      }
      // AI: было "&&" вместо "|" - G и B превращались в 0/1
      globalColor        = ((uint32_t)packet->property_values[9] << 16) | ((uint32_t)packet->property_values[10] << 8) | (uint32_t)packet->property_values[11];
      setEffect(packet->property_values[4]);
      break;

    // Включить специальный эффект
    case CMD_SPCEFFECT:
      // AI: 0..5 - спец-режимы, 6 - команда "выключение ночных часов"; значения вне диапазона отсекаются в applySpecialCommand()
      applySpecialCommand(packet->property_values[4]);
      break;

    // Включить отображение текста, переданного в параметре 4 и далее
    case CMD_RUNTEXT: {
      // property_values[4] - char* null terminated string
      // AI: текст может прийти без завершающего нуля - длину ограничить размером массива property_values
      // (раньше String text(buf) читал за пределы пакета)
      char* buf = (char*)(&packet->property_values[4]);
      uint16_t len = 0;
      const uint16_t maxLen = sizeof(packet->property_values) - 4;
      while (len < maxLen && buf[len] != '\0') len++;
      String text;
      text.concat(buf, len);
      setImmediateText(text);
      break;
     }

    // Остановить бегущую строку, если она отображается
    case CMD_STOPTEXT:
      // Если ширина матрицы на мастере отличается от ширины устройства -
      // текст принудительно останавливать не нужно - на мастере он уже может пробежать,
      // а на более широкой матрице - все еще отображаться
      mandatoryStopText = masterWidth > 0 && pWIDTH <= masterWidth;
      break;

    case CMD_TIME:
      // Установка текущего времени
      //   Канал 4 = x - год (без века) -  20xx
      //   Канал 5 = x - месяц
      //   Канал 6 = x - день
      //   Канал 7 = x - часы
      //   Канал 8 = x - минуты
      //   Канал 9 = x - секунды
      setCurrentTime(packet->property_values[7], packet->property_values[8], packet->property_values[9],
                     packet->property_values[6], packet->property_values[5], 2000+packet->property_values[4]);
      break;

    case CMD_SPEED:
      // Скорость текущего эффекта
      syncEffectSpeed    = packet->property_values[4];              // Скорость эффекта
      setTimersForMode(thisMode);
      break;

    case CMD_CONTRAST:
      // Контрастность текущего эффекта
      syncEffectContrast = packet->property_values[4];              // Контраст эффекта
      break;

    case CMD_PARAM1:
      // Параметр-1 текущего эффекта
      syncEffectParam1   = packet->property_values[4];              // Параметр эффекта 1
      break;

    case CMD_PARAM2:
      // Параметр-2 текущего эффекта
      syncEffectParam2   = packet->property_values[4];              // Параметр эффекта 2
      break;

    case CMD_COLOR:
      // globalColor
      // AI: было "&&" вместо "|" - G и B превращались в 0/1
      globalColor = ((uint32_t)packet->property_values[4] << 16) | ((uint32_t)packet->property_values[5] << 8) | (uint32_t)packet->property_values[6];
      break;

    case CMD_DIMENSION:
    {
      // Ширина и высота MASTER - матрицы
      uint8_t ww = packet->property_values[4];
      uint8_t hh = packet->property_values[5];
      // AI: размеры вне допустимых пределов (нулевые, больше объёма кадра) игнорируются
      if (isValidMasterSize(ww, hh) && (masterWidth != ww || masterHeight != hh)) {
        masterWidth  = ww;
        masterHeight = hh;
        FastLED.clear();
      }
      break;
    }

    case CMD_TEXTSPEED:
      // Скорость прокрутки текста
      textScrollSpeed = packet->property_values[4];
      textTimer.setInterval(textScrollSpeed);
      break;

    case CMD_CLOCKSPEED:
      // Скорость прокрутки часов
      clockScrollSpeed = packet->property_values[4];
      if (clockScrollSpeed > 254) {
        clockTimer.stopTimer();
        CLOCK_XC = pWIDTH / 2 + 1;
      } else {
        clockTimer.setInterval(clockScrollSpeed);
      }
      break;
  }
}

// ---------------------------------------------------
// Отправка команд в пакете E1.31 клиентам
// ---------------------------------------------------

// Проверка готовности канала отправки команд E1.31: вещатель и пакет созданы
bool e131CanSend() {
  return (workMode == MASTER) && (e131 != NULL) && (e131_packet != NULL);
}

// То же для команд, которые отправляются только в режиме синхронизации COMMAND
bool e131CanSendSync() {
  return e131CanSend() && (syncMode == COMMAND);
}

void makeCommandPacket(uint8_t cmd, e131_packet_t *packet) {
  packet->property_values[1] = 0xAA;
  packet->property_values[2] = 0x55;
  packet->property_values[3] = cmd;
}

void commandTurnOnOff(bool value) {
  if (!e131CanSend()) return;
  makeCommandPacket(CMD_TURNONOFF, e131_packet);
  e131_packet->property_values[4] = value ? 1 :0;
  e131->sendPacket(e131_packet, START_UNIVERSE, 170);
  delay(5);
  // DEBUGLN("SEND CMD_TURNONOFF");
}

void commandAuxActive(bool value) {
  if (!e131CanSend()) return;
  makeCommandPacket(CMD_AUXACTIVE, e131_packet);
  e131_packet->property_values[4] = value ? 1 :0;
  e131->sendPacket(e131_packet, START_UNIVERSE, 170);
  delay(5);
  // DEBUGLN("SEND CMD_AUXACTIVE");
}

void commandAlarming(bool value) {
  if (!e131CanSend()) return;
  makeCommandPacket(CMD_ALARMING, e131_packet);
  e131_packet->property_values[4] = value ? 1 :0;
  e131->sendPacket(e131_packet, START_UNIVERSE, 170);
  delay(5);
  // DEBUGLN("SEND CMD_ALARMING");
}

void commandSetBrightness(uint8_t value) {
  if (!e131CanSend()) return;
  makeCommandPacket(CMD_BRIGHTNESS, e131_packet);
  e131_packet->property_values[4] = value;
  e131->sendPacket(e131_packet, START_UNIVERSE, 170);
  delay(5);
  // DEBUGLN("SEND CMD_BRIGHTNESS");
}

void commandSetSpecialBrightness(uint8_t value) {
  if (!e131CanSend()) return;
  makeCommandPacket(CMD_SPCBRIGHTNESS, e131_packet);
  e131_packet->property_values[4] = value;
  e131->sendPacket(e131_packet, START_UNIVERSE, 170);
  delay(5);
  // DEBUGLN("SEND CMD_SPCBRIGHTNESS");
}

void commandSetCurrentBrightness(uint8_t value) {
  if (!e131CanSend()) return;
  makeCommandPacket(CMD_CURBRIGHTNESS, e131_packet);
  e131_packet->property_values[4] = value;
  e131->sendPacket(e131_packet, START_UNIVERSE, 170);
  delay(5);
  // DEBUGLN("SEND CMD_CURBRIGHTNESS");
}

void commandSetImmediateText(const String& str) {
  if (!e131CanSendSync()) return;
  makeCommandPacket(CMD_RUNTEXT, e131_packet);
  // AI: не записывать текст за пределы property_values[4..512] (включая завершающий ноль)
  uint16_t maxLen = sizeof(e131_packet->property_values) - 4;
  uint16_t len = str.length() + 1;
  if (len > maxLen) len = maxLen;
  str.getBytes(&e131_packet->property_values[4], len);
  e131->sendPacket(e131_packet, START_UNIVERSE, 170);
  delay(5);
  // DEBUGLN("SEND CMD_RUNTEXT");
}

void commandStopText() {
  if (!e131CanSendSync()) return;
  makeCommandPacket(CMD_STOPTEXT, e131_packet);
  e131->sendPacket(e131_packet, START_UNIVERSE, 170);
  delay(5);
  // DEBUGLN("SEND CMD_STOPTEXT");
}

void commandSetCurrentTime(uint8_t hh, uint8_t mm, uint8_t ss, uint8_t dd, uint8_t nn, uint16_t yy) {
  if (!e131CanSendSync()) return;
  makeCommandPacket(CMD_TIME, e131_packet);
  // Раскладка полей - как в приёмнике (processCommandPacket, case CMD_TIME):
  //   property_values[4] - год без века (20xx), [5] - месяц, [6] - день,
  //   [7] - часы, [8] - минуты, [9] - секунды
  e131_packet->property_values[4] = yy % 100;
  e131_packet->property_values[5] = nn;
  e131_packet->property_values[6] = dd;
  e131_packet->property_values[7] = hh;
  e131_packet->property_values[8] = mm;
  e131_packet->property_values[9] = ss;
  e131->sendPacket(e131_packet, START_UNIVERSE, 170);
  delay(5);
  // DEBUGLN("SEND CMD_TIME");
}

void commandSetMode(int8_t value) {
  if (!e131CanSendSync()) return;
  makeCommandPacket(CMD_EFFECT, e131_packet);
  e131_packet->property_values[4]  = value;
  e131_packet->property_values[5]  = effectSpeed[value];
  e131_packet->property_values[6]  = effectContrast[value];
  e131_packet->property_values[7]  = effectScaleParam[value];
  e131_packet->property_values[8]  = effectScaleParam2[value];

  CRGB color = CRGB(globalColor);
  e131_packet->property_values[9]  = color.r;
  e131_packet->property_values[10] = color.g;
  e131_packet->property_values[11] = color.b;

  e131_packet->property_values[12] = pWIDTH;
  e131_packet->property_values[13] = pHEIGHT;

  e131->sendPacket(e131_packet, START_UNIVERSE, 170);
  delay(5);
  // DEBUGLN("SEND CMD_EFFECT");
}

void commandSetSpecialMode(int8_t value) {
  if (!e131CanSendSync()) return;
  makeCommandPacket(CMD_SPCEFFECT, e131_packet);
  e131_packet->property_values[4] = value;
  e131->sendPacket(e131_packet, START_UNIVERSE, 170);
  delay(5);
  // DEBUGLN("SEND CMD_SPCEFFECT");
}

void commandSetEffectSpeed(uint8_t value) {
  if (!e131CanSendSync()) return;
  makeCommandPacket(CMD_SPEED, e131_packet);
  e131_packet->property_values[4] = value;
  e131->sendPacket(e131_packet, START_UNIVERSE, 170);
  delay(5);
  // DEBUGLN("SEND CMD_SPEED");
}

void commandSetEffectContrast(uint8_t value) {
  if (!e131CanSendSync()) return;
  makeCommandPacket(CMD_CONTRAST, e131_packet);
  e131_packet->property_values[4] = value;
  e131->sendPacket(e131_packet, START_UNIVERSE, 170);
  delay(5);
  // DEBUGLN("SEND CMD_CONTRAST");
}

void commandSetEffectParam(uint8_t value) {
  if (!e131CanSendSync()) return;
  makeCommandPacket(CMD_PARAM1, e131_packet);
  e131_packet->property_values[4] = value;
  e131->sendPacket(e131_packet, START_UNIVERSE, 170);
  delay(5);
  // DEBUGLN("SEND CMD_PARAM1");
}

void commandSetEffectParam2(uint8_t value) {
  if (!e131CanSendSync()) return;
  makeCommandPacket(CMD_PARAM2, e131_packet);
  e131_packet->property_values[4] = value;
  e131->sendPacket(e131_packet, START_UNIVERSE, 170);
  delay(5);
  // DEBUGLN("SEND CMD_PARAM2");
}

void commandSetGlobalColor(uint32_t col) {
  if (!e131CanSendSync()) return;
  makeCommandPacket(CMD_COLOR, e131_packet);
  CRGB color = CRGB(col);
  e131_packet->property_values[4] = color.r;
  e131_packet->property_values[5] = color.g;
  e131_packet->property_values[6] = color.b;
  e131->sendPacket(e131_packet, START_UNIVERSE, 170);
  delay(5);
  // DEBUGLN("SEND CMD_COLOR");
}

void commandSetDimension(uint8_t w, uint8_t h) {
  if (!e131CanSendSync()) return;
  makeCommandPacket(CMD_DIMENSION, e131_packet);
  e131_packet->property_values[4] = w;
  e131_packet->property_values[5] = h;
  e131->sendPacket(e131_packet, START_UNIVERSE, 170);
  delay(5);
  // DEBUGLN("SEND CMD_DIMENSION");
}

void commandSetTextSpeed(uint8_t value) {
  if (!e131CanSendSync()) return;
  makeCommandPacket(CMD_TEXTSPEED, e131_packet);
  e131_packet->property_values[4] = value;
  e131->sendPacket(e131_packet, START_UNIVERSE, 170);
  delay(5);
  // DEBUGLN("SEND CMD_TEXTSPEED");
}

void commandSetClockSpeed(uint8_t value) {
  if (!e131CanSendSync()) return;
  makeCommandPacket(CMD_CLOCKSPEED, e131_packet);
  e131_packet->property_values[4] = value;
  e131->sendPacket(e131_packet, START_UNIVERSE, 170);
  delay(5);
  // DEBUGLN("SEND CMD_CLOCKSPEED");
}

void debugSyncCommand(uint8_t cmd) {
  switch(cmd) {
    //case CMD_TURNONOFF:       DEBUGLN(F("GOT CMD_TURNONOFF"));      break;
    //case CMD_BRIGHTNESS:      DEBUGLN(F("GOT CMD_BRIGHTNESS"));     break;
    //case CMD_SPCBRIGHTNESS:   DEBUGLN(F("GOT CMD_SPCBRIGHTNESS"));  break;
    //case CMD_EFFECT:          DEBUGLN(F("GOT CMD_EFFECT"));         break;
    //case CMD_SPCEFFECT:       DEBUGLN(F("GOT CMD_SPCEFFECT"));      break;
    //case CMD_RUNTEXT:         DEBUGLN(F("GOT CMD_RUNTEXT"));        break;
    //case CMD_STOPTEXT:        DEBUGLN(F("GOT CMD_STOPTEXT"));       break;
    //case CMD_TIME:            DEBUGLN(F("GOT CMD_TIME"));           break;
    //case CMD_SPEED:           DEBUGLN(F("GOT CMD_SPEED"));          break;
    //case CMD_CONTRAST:        DEBUGLN(F("GOT CMD_CONTRAST"));       break;
    //case CMD_PARAM1:          DEBUGLN(F("GOT CMD_PARAM1"));         break;
    //case CMD_PARAM2:          DEBUGLN(F("GOT CMD_PARAM2"));         break;
    //case CMD_COLOR:           DEBUGLN(F("GOT CMD_COLOR"));          break;
    //case CMD_DIMENSION:       DEBUGLN(F("GOT CMD_DIMENSION"));      break;
    //case CMD_TEXTSPEED:       DEBUGLN(F("GOT CMD_TEXTSPEED"));      break;
    //case CMD_CLOCKSPEED:      DEBUGLN(F("GOT CMD_CLOCKSPEED"));     break;
    //case CMD_CURBRIGHTNESS:   DEBUGLN(F("GOT CMD_CURBRIGHTNESS"));  break;
    //case CMD_AUXACTIVE:       DEBUGLN(F("GOT CMD_AUXACTIVE"));      break;
    //case CMD_ALARMING:        DEBUGLN(F("GOT CMD_ALARMING"));       break;
    //default:                  DEBUGLN(F("UNCNOWN SYNC COMMAND"));   break;
  }
}
#endif
