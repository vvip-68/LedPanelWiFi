# LedPanelWiFi v1.14 + 23 эффекта из коллекции effects.ino

Папка: `LedPanelWiFi-main/firmware/LedPanelWiFi_v1.14` (ветка main с GitHub vvip-68/LedPanelWiFi).

## Что перенесено

### Настройки (как в рабочей прошивке панели)
`a_def_hard.h` (профиль ESP8266 / DEVICE_VARIANT 0):

| Параметр | Значение |
|---|---|
| A_DEF_DEVC / A_DEF_PASS | 0 / 0 (настройки в этих файлах, без отдельных a_def_devc.h) |
| WIDTH / HEIGHT | 32 / 8 |
| MATRIX_TYPE / MATRIX_INDEX | 0 / 1 |
| CONNECTION_ANGLE / STRIP_DIRECTION | 1 / 3 |
| LED_PIN / PIN_BTN | D4 / D1 |
| USE_BUTTON / USE_POWER | 0 / 0 |
| USE_SD / USE_MP3 / USE_TM1637 / USE_E131 / USE_MQTT | 0 / 0 / 0 / 0 / 0 |
| USE_WEATHER / BIG_FONT | 1 / 0 |

`a_def_soft.h`: `NETWORK_SSID "1-old"`, пароль, `DEFAULT_IP 192.168.1.123`,
`WEATHER_REGION_YDX 36`, `EEPROM_OK` 0xE3 → 0xE4 (одноразовый сброс настроек эффектов).

`eeprom.ino`: `EEPROM_MAX` 1536 → 2048 (больше эффектов = больше блоков параметров:
800 + 74×10 = 1540 байт).

### Эффекты (23 шт., ID 47…69)
Метель, Комета, Мячики, Метаболз, Спирали, Ливень, Вихри, Волны, Огонь 2018, Прыжки,
Лавовая лампа, ДНК, Попкорн, Осциллятор, Огонь 2020, Притяжение, Дым, Nexus,
Звёздное поле, Песок, Магма, Огонь 2021, Lumenjer.

Существующие «Анимация / Погода / Слайды / SD-Карта» сдвинуты на ID 70…73,
`MAX_EFFECT_SUPPORT` 51 → 74, строка `IDX_LINE` расширена до 76 символов
(раньше кодировалось максимум 62 эффекта).

Названия добавлены во все 5 языков (`a_def_lang.h`: RUS/ENG/ESP/LAT/POL).

Файлы:
* `fx3.h` — переходник/диспетчер (namespace `fx3`, общий пул переменных, палитры, `drawPixelXYF`);
* `fx3_effects.h` — сгенерированный порт эффектов (из `effects.ino`, что лежит рядом с папкой GyverPanelWiFi-master);
* `custom.ino` — `#include "fx3.h"`, вызов `fx3::fx3_processEffect()`, свой шаг кадра 10…45 мс;
* `a_def_soft.h` — ID эффектов, `MAX_EFFECT_SUPPORT`, `IDX_LINE`.

## Сборка (проверена, arduino-cli)

```
Sketch uses 716204 bytes (68%) of program storage space
Global variables use 50440 bytes (62%) of dynamic memory
```

Библиотеки — ТОЛЬКО в такой комбинации (иначе проект не собирается):

* **FastLED 3.6.0** (`libraries/для esp8266 core 3.1.2 FastLed 3.6.0/FastLED.zip`) —
  с 3.9+ ломается `blur2d`/XYMap-совместимость и подтягивается встроенный ArduinoJson;
* **ArduinoJson 6.21.5** (из `libraries/ArduinoJson`);
* **ESPAsyncWebServer 1.2.3** + AsyncTCP/ESPAsyncTCP из `libraries`.

Команда (из корня `GyverPanelWiFi-master`):

```
arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 ^
  --libraries "LedPanelWiFi-main\libraries" ^
  --libraries "_port_tools\lp360" ^
  --build-path "build_lp" "LedPanelWiFi-main\firmware\LedPanelWiFi_v1.14"
```

## Прошивка по OTA

Web-интерфейс (файлы в LittleFS) OTA не затрагивает — он останется рабочим,
как только на устройстве снова будет LedPanelWiFi:

```
& "$env:LOCALAPPDATA\Programs\Python\Python312\python.exe" `
  "$env:LOCALAPPDATA\Arduino15\packages\esp8266\hardware\esp8266\3.1.2\tools\espota.py" `
  -i 192.168.1.123 -f "C:\Users\xyyx\Desktop\GyverPanelWiFi-master\OTA\LedPanelWiFi_v1.14_32x8_fx3.bin" -r
```

После первого запуска один раз сбросятся настройки эффектов (EEPROM_OK), Wi-Fi
и IP (LittleFS) сохранятся.

---

## Изменения (25.11.2026)

Удалены три эффекта, вызывавшие аппаратное исключение (Exception) при переключении:
- **Попкорн** (popcornRoutine)
- **Lumenjer** (lumenjerRoutine)
- **Метаболз** (MetaBallsRoutine)

Причина падений у оставшихся эффектов была в уменьшении массива палитр с 9 до 6 (palette_arr/irePalettes):
эффекты считают индекс как Scale * 0.0899 (0..8) и выходили за границу массива. Палитры возвращены к 9 элементам.

Итоговая нумерация портированных эффектов: 47..66, далее Анимация 67, Погода 68, Слайды 69, SD-Карта 70;
MAX_EFFECT_SUPPORT = 71.

