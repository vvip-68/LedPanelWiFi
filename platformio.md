# Сборка проекта LedPanelWiFi через PlatformIO

PlatformIO — бесплатная экосистема сборки встраиваемых проектов: ставится как расширение к VSCode или как
консольная утилита `pio`. Проект полностью настроен для сборки через PlatformIO — конфигурация находится
в файле `platformio.ini` в корне репозитория (рядом с этим файлом). Сборка через Arduino IDE при этом
продолжает работать как раньше.

Особенность настройки проекта: `src_dir` в `platformio.ini` указывает прямо на папку скетча
`firmware/LedPanelWiFi_v1.14`, а `lib_dir` — на папку `libraries` с авторскими (патчеными) библиотеками.
Поэтому копировать скетч в отдельную папку для сборки через PlatformIO не нужно.

## 1. Установка PlatformIO в чистый VSCode

- Установите VSCode (https://code.visualstudio.com) и Python 3.6+ (https://www.python.org/downloads), если их нет.
- Запустите VSCode, откройте панель расширений (Ctrl+Shift+X), найдите "PlatformIO IDE" (издатель PlatformIO) — Install.
- При первом открытии вкладки PlatformIO (значок "домик" в левой панели VSCode) расширение само установит
  PlatformIO Core в профиль пользователя (`~/.platformio`) и при необходимости свой Python (penv).
- Вместо VSCode можно поставить только PlatformIO Core из командной строки — `pip install -U platformio`,
  проверка установки — команда `pio --version`.

## 2. Открыть проект

- В VSCode: "File -> Open Folder" -> выбрать КОРНЕВУЮ папку репозитория, в которой лежит файл `platformio.ini`
  (не папку скетча `firmware/LedPanelWiFi_v1.14`).
- Файл `platformio.ini` уже содержит всё необходимое: версии платформ и библиотек, разметку разделов памяти
  (`board_build.partitions = esp32_4MiB_noota.csv` — app 2 МБ + littlefs 1.94 МБ, без OTA), подключение
  патченых библиотек из папки `libraries` проекта и настройки монитора порта.
- **Перед первой сборкой** распакуйте `firmware/LedPanelWiFi_v1.14/public.zip` в папку скетча — в архиве лежат
  шаблоны `a_def_devc.h` и `a_def_pass.h`, без которых проект не соберётся (подробно — раздел 3).

## 3. Где задаются параметры устройства

**Перед первой сборкой нужно подготовить два личных файла настроек** — в репозиторий они не входят:

1. В папке скетча `firmware/LedPanelWiFi_v1.14/` лежит архив `public.zip` с примерами `a_def_devc.h` и `a_def_pass.h`.
2. Распакуйте архив в эту же папку (рядом с `a_def_hard.h`) и отредактируйте значения под своё устройство.
   Пока файлов нет, сборка останавливается на первой же строке `#include "a_def_devc.h"` / `#include "a_def_pass.h"`
   (`fatal error: a_def_devc.h: No such file or directory`).

| Файл | Что настраивается | В git |
|---|---|---|
| `firmware/LedPanelWiFi_v1.14/a_def_hard.h` | служебный файл: `FASTLED_OVERCLOCK`, подключение остальных заголовков (`a_def_devc.h`, `a_def_lang.h`, `a_def_pass.h`), размеры буферов очередей команд; параметров устройства в нём нет | да |
| `firmware/LedPanelWiFi_v1.14/a_def_devc.h` | **все параметры устройства**: `DEVICE_ID` (выбор профиля), матрица (`WIDTH`, `HEIGHT`, `MATRIX_TYPE`, ...), `COLOR_ORDER`/`LED_CHIP`, `USE_*`, пины, `HOST_NAME`, `LANG`, `DEFAULT_IP`, `GTW`, `BRIGHTNESS`, `TZONE`, `WEATHER_REGION_YDX`, `WEATHER_REGION_OWM`, параметры бегущей строки | **нет** (локальный; пример — в `public.zip`) |
| `firmware/LedPanelWiFi_v1.14/a_def_pass.h` | `NETWORK_SSID`, `NETWORK_PASS`, `OWM_WEATHER_API_KEY` (ключи и пароли) | **нет** (локальный; пример — в `public.zip`) |
| `firmware/LedPanelWiFi_v1.14/a_def_soft.h` | значения по умолчанию параметров программы и эффектов — применяются, если параметр не задан в `a_def_devc.h` / `a_def_pass.h` (все они в блоках `#ifndef ...`) | да |

Переключателей `A_DEF_DEVC` и `A_DEF_PASS` в проекте больше нет — они удалены из `a_def_hard.h`, файлы
`a_def_devc.h` и `a_def_pass.h` подключаются безусловно (`a_def_hard.h`, строки 22 и 84; сам `a_def_hard.h`
после чистки сократился до 134 строк).

### Профили устройств (`a_def_devc.h`)

- Настройки профилей лежат в `firmware/LedPanelWiFi_v1.14/a_def_devc.h`. Файл в начале делает `#undef` почти всех
  параметров и задаёт свои значения — т.е. он **переопределяет** то, что определено в `a_def_hard.h` / `a_def_soft.h`.
- Профиль устройства выбирается строкой `#define DEVICE_ID N`; 
  (это нужно для env `esp8266`, см. раздел 4). Далее активна ровно одна секция `#if (DEVICE_ID == N) ... #endif`.
  Если номер не совпал ни с одной секцией — компиляция прерывается сообщением
  `#error Нет определения параметров для указанного DEVICE_ID` (в конце файла).
- В примере из `public.zip` приведены образцы профилей для ESP8266 и ESP32 — это шаблон для копирования:
  добавьте нужное количество секций `#if (DEVICE_ID == N) ... #endif` под свои устройства и перечислите их
  в комментарии рядом с `#define DEVICE_ID`.
- Профили 6..11 — по контроллерам: у каждого профиля матрица 32x8, полный набор аппаратуры (`USE_BUTTON`,
  `USE_SD`, `USE_TM1637`, `USE_MP3`, `USE_POWER`, `USE_ALARM`, `USE_AUX` = 1) и **таблица распределения пинов**
  в начале секции профиля:
  - профиль 6 — ESP32-WROOM-32 (classic ESP32);
  - профиль 7 — ESP32-S2 / ESP32-S2 mini (supermini);
  - профиль 8 — ESP32-S3 / ESP32-S3 mini (supermini);
  - профиль 9 — ESP32-C3 / ESP32-C3 mini (supermini);
  - профиль 10 — ESP32-C5 / ESP32-C5 mini (supermini);
  - профиль 11 — ESP32-C6 / ESP32-C6 mini (supermini).
- Внутри секции `DEVICE_ID` настройки разделены по микроконтроллеру:
  - `#if defined(ESP8266)` — Wemos D1 mini / NodeMCU (профили 0, 1, 3);
  - `#if defined(ESP32)` + `#if (CONFIG_IDF_TARGET_ESP32)` / `_ESP32S2` / `_ESP32S3` / `_ESP32C3` / `_ESP32C5` / `_ESP32C6` —
    блоки пинов (`LED_PIN`, `PIN_BTN`, `SRX`, `STX`, `POWER_PIN`, `ALARM_PIN`, `AUX_PIN`, `SD_CS_PIN`, `DIO`, `CLK`).
    Остальные параметры (матрица, `USE_*`) в секции профиля общие для всех чипов ESP32. Если профиль 6..11 собран
    под чужой чип, компиляция останавливается `#error` с подсказкой, какой номер профиля нужен;
  - для профилей 7 (S2), 8 (S3) и 11 (C6) есть выбор варианта платы `#if (BOARD_MINI == 1)` — classic или
    mini/supermini (флаг сборки `-DBOARD_MINI=1` в env `*_mini`, раздел 4); у профилей 6 (WROOM-32), 9 (C3) и
    10 (C5) наборы пинов classic и mini совпадают (отличие плат — только в количестве выведенных GPIO).
- Поэтому **пины выбираются автоматически** по целевому чипу сборки (`CONFIG_IDF_TARGET_xxx` определяется ядром),
  номеру профиля (`DEVICE_ID`) и варианту платы (`BOARD_MINI`): один и тот же `a_def_devc.h` собирается под любой
  поддерживаемый контроллер, достаточно выбрать соответствующий env (см. раздел 4).

### Ключи и пароли (`a_def_pass.h`)

- `NETWORK_SSID`, `NETWORK_PASS`, `OWM_WEATHER_API_KEY` берутся из `firmware/LedPanelWiFi_v1.14/a_def_pass.h`
  (файл локальный, в репозиторий не входит; подключается в `a_def_hard.h`, строка 84). Файл делает `#undef`
  и задаёт свои значения, поэтому значения по умолчанию из `a_def_soft.h` (`"your-ssid"`, `"your-password"` —
  строки 20-25, пример ключа — строки 480-483) не используются.
- В примере из `public.zip`: `NETWORK_SSID "your-ssid"`, `NETWORK_PASS "your-pass"` и пример ключа
  `OWM_WEATHER_API_KEY` — замените их на свои (ключ OpenWeatherMap бесплатно выдаётся на openweathermap.org).

## 4. Профили сборки (env) в `platformio.ini`

| env            | board PlatformIO                                                | вариант платы | чип / ветка пинов                                                                                    |
|----------------|-----------------------------------------------------------------|---------------|------------------------------------------------------------------------------------------------------|
| `esp32`        | `esp32dev` (ESP32 Dev Module)                                   | classic       | ESP32-WROOM-32, `CONFIG_IDF_TARGET_ESP32` — профиль 6 (`-DDEVICE_ID=6`)                              |
| `esp32s2`      | `nodemcu-32s2`                                                  | classic       | ESP32-S2, `CONFIG_IDF_TARGET_ESP32S2` — профиль 7 (`-DDEVICE_ID=7`)                                  |
| `esp32s2_mini` | `lolin_s2_mini` (WEMOS LOLIN S2 mini)                           | mini          | ESP32-S2, профиль 7, `-DBOARD_MINI=1`                                                                |
| `esp32s3`      | `esp32-s3-devkitc-1`                                            | classic       | ESP32-S3, `CONFIG_IDF_TARGET_ESP32S3` — профиль 8 (`-DDEVICE_ID=8`); флеш занижен до 4 МБ (см. ниже) |
| `esp32s3_mini` | `lolin_s3_mini`                                                 | mini          | ESP32-S3, профиль 8, `-DBOARD_MINI=1`                                                                |
| `esp32c3`      | `esp32-c3-devkitm-1`                                            | classic       | ESP32-C3, `CONFIG_IDF_TARGET_ESP32C3` — профиль 9 (`-DDEVICE_ID=9`); Serial — USB CDC                |
| `esp32c3_mini` | `esp32-c3-devkitm-1` + вариант ядра `nologo_esp32c3_super_mini` | supermini     | ESP32-C3, профиль 9, `-DBOARD_MINI=1`; Serial — USB CDC                                              |
| `esp32c5`      | `esp32-c5-devkitc-1`                                            | classic       | ESP32-C5, `CONFIG_IDF_TARGET_ESP32C5` — профиль 10 (`-DDEVICE_ID=10`)                                |
| `esp32c5_mini` | `esp32-c5-devkitc-1`                                            | mini          | ESP32-C5, профиль 10, `-DBOARD_MINI=1` (вариант пинов ядра у C5 один — пины те же)                   |
| `esp32c6`      | `esp32-c6-devkitc-1`                                            | classic       | ESP32-C6, `CONFIG_IDF_TARGET_ESP32C6` — профиль 11 (`-DDEVICE_ID=11`); флеш занижен до 4 МБ          |
| `esp32c6_mini` | `esp32-c6-devkitc-1` + вариант ядра `makergo_c6_supermini`      | supermini     | ESP32-C6, профиль 11, `-DBOARD_MINI=1`                                                               |
| `esp32s3_zero` | `esp32-s3-devkitc-1` + вариант ядра `waveshare_esp32_s3_zero`   | zero          | ESP32-S3-Zero (Waveshare), профиль 8, `-DBOARD_ZERO=1`; флеш занижен до 4 МБ; SD — SPI2 через GPIO-матрицу |
| `esp32c6_zero` | `esp32-c6-devkitc-1` + вариант ядра `waveshare_esp32_c6_zero`   | zero          | ESP32-C6-Zero (Waveshare), профиль 11, `-DBOARD_ZERO=1`; флеш занижен до 4 МБ                        |
| `esp32c3_xiao` | `esp32-c3-devkitm-1` + вариант ядра `XIAO_ESP32C3`              | xiao          | Seeed XIAO ESP32-C3, профиль 9, `-DBOARD_MINI=0 -DBOARD_XIAO=1`; Serial — USB CDC; USE_SD=0           |
| `esp32c5_xiao` | `esp32-c5-devkitc-1` + вариант ядра `XIAO_ESP32C5`              | xiao          | Seeed XIAO ESP32-C5, профиль 10, `-DBOARD_XIAO=1`; Serial — USB CDC; USE_SD=0                         |
| `esp32c6_xiao` | `esp32-c6-devkitc-1` + вариант ядра `XIAO_ESP32C6`              | xiao          | Seeed XIAO ESP32-C6, профиль 11, `-DBOARD_XIAO=1`; флеш 4 МБ; Serial — USB CDC; USE_SD=0              |
| `esp8266`      | `d1_mini`                                                       | —             | ESP8266, профиль 0 (`-DDEVICE_ID=0`)                                                                 |

Пояснения к таблице:

- Флаги `build_flags` задают профиль (`-DDEVICE_ID=N`) и вариант платы (`-DBOARD_MINI=1` для mini/supermini);
  в `a_def_devc.h` `DEVICE_ID` и `BOARD_MINI` объявлены в `#ifndef ... #endif` — это значения по умолчанию
  (`DEVICE_ID 6`, `BOARD_MINI 0`) для сборки в Arduino IDE.
- `default_envs = esp32` (профиль по умолчанию — ESP32-WROOM-32).
- Mini/supermini-платам нужен свой вариант пинов ядра — он задан опцией `board_build.variant`
  (env `esp32c3_mini`, `esp32c6_mini`): `nologo_esp32c3_super_mini` (SPI 7/6/5/4, I2C 8/9) и
  `makergo_c6_supermini` (SPI 4/5/6/7, I2C 20/19, встроенные LED GPIO15 и RGB GPIO8).
- ESP32-C3 (`esp32c3`, `esp32c3_mini`): Serial выведен в USB CDC (`-DARDUINO_USB_MODE=1 -DARDUINO_USB_CDC_ON_BOOT=1`),
  т.к. GPIO20/21 (UART0) в профиле 9 отданы под `ALARM_PIN`/`AUX_PIN`. В Arduino IDE — «USB CDC On Boot: Enabled».
- ESP32-C5 (профиль 10) и ESP32-C6 (профиль 11): платы в проекте не было — сборка проверена только на компиляцию,
  пины предложены по документации и на железе не проверялись. Serial на C5 — UART0 (GPIO11/GPIO12), для вывода через
  USB добавьте `-DARDUINO_USB_CDC_ON_BOOT=1`; на C6 Serial — UART0 (GPIO16/GPIO17).
- ESP32-S2 mini и S3 mini: в board json плат включены PSRAM и USB CDC / USB-режим.

### Если плата ESP32-S3 или ESP32-C6 у вас с 8 МБ флеш (env `esp32s3`, `esp32c6`)

Платы `esp32-s3-devkitc-1` (ESP32S3 Dev Module) и `esp32-c6-devkitc-1` (ESP32C6 Dev Module) в PlatformIO
по умолчанию рассчитаны на 8 МБ (`upload.flash_size = 8MB`, `upload.maximum_size = 8388608`), а в `platformio.ini`
флеш намеренно занижен до 4 МБ — под модуль на 4 МБ и разметку `esp32_4MiB_noota.csv` из `[esp32_base]`.

- **Плата S3 или C6 с 8 МБ флеш:** уберите из секции env (`[env:esp32s3]` / `[env:esp32c6]`) строки
  `board_upload.flash_size = 4MB` и `board_upload.maximum_size = 4194304` (вернутся значения платы по
  умолчанию — 8 МБ) либо пропишите явно `board_upload.flash_size = 8MB` и
  `board_upload.maximum_size = 8388608`. Зачем: эти параметры попадают в заголовок образа
  (`esptool elf2image --flash-size`) и в лимит размера при проверке сборки, поэтому они должны
  соответствовать реальному объёму флеш платы.
- **Разметка `esp32_4MiB_noota.csv` при этом остаётся рабочей** — она занимает только первые 4 МБ флеш
  (app0 2 МБ + littlefs 1.94 МБ), остальные 4 МБ просто не используются. Ничего больше менять не нужно.
- **Если хотите задействовать все 8 МБ** — укажите в env другую разметку, например готовую
  из ядра: `board_build.partitions = default_8MB.csv`. Имя файла из папки
  `framework-arduinoespressif32/tools/partitions` можно писать прямо в `board_build.partitions` —
  PlatformIO сначала ищет файл там, а если не находит, считает путь относительным корня проекта (как
  `esp32_4MiB_noota.csv`). В `default_8MB.csv`: app0/app1 по 0x330000 (3.19 МБ, OTA сохраняется —
  появляется второй слот app1) + spiffs 0x180000 (1.5 МБ). Прошивка (1.8-2.0 МБ) влезает в такой слот с запасом,
  `data` (824 КБ в блоках 4 КБ) — в раздел 1.5 МБ.
- Другие разметки ядра на 8 МБ: подходят `matter_8MB.csv` и `zigbee_zczr_8MB.csv` (app по 0x340000 = 3.25 МБ
  ×2 + spiffs ~1.34 МБ); **не подходят**: `large_spiffs_8MB.csv` (слот app 0x140000 = 1.25 МБ — прошивка
  1.8-2.0 МБ не влезет), `max_app_8MB.csv` (один factory-слот 7.875 МБ, раздела spiffs нет → LittleFS не
  смонтируется и веб-интерфейс не заработает), `default_ffat_8MB.csv` / `large_ffat_8MB.csv` (FATFS вместо
  spiffs — `LittleFS.begin()` без метки монтирует только раздел подтипа spiffs). Свою разметку кладите
  CSV-файлом в корень проекта и указывайте её имя в `board_build.partitions`.
- Для плат `esp32s3_mini` (LOLIN S3 Mini) и `esp32c6_mini` (MakerGO C6 SuperMini) ничего менять не нужно —
  это модули на 4 МБ, env уже под них.

Замечания по профилям:

- Все ESP32-env наследуются от `[esp32_base]` (`espressif32@^9.0.0` — Arduino core 4.0.0, разметка
  `esp32_4MiB_noota.csv`, `lib_deps`, `lib_ignore`), `esp8266` — от `[esp8266_base]` (`espressif8266@^4.2.1` —
  Arduino core 3.1.2, `board_build.ldscript = eagle.flash.4m2m.ld`).
- **Свой env** делается копированием секции: поменять `board = ...` (список плат — `pio boards espressif32`
  или `pio boards espressif8266`) и при необходимости добавить `build_flags`. Если плата рассчитана на 8/16 МБ флеш,
  разметка `esp32_4MiB_noota.csv` всё равно рабочая (она в пределах первых 4 МБ), но `board_upload.flash_size`
  лучше привести к реальному объёму флеш платы (порядок действий для платы S3 на 8 МБ — в разделе
  «Если плата ESP32-S3 у вас с 8 МБ флеш» выше).
- **Другой профиль для ESP8266**: поменять `-DDEVICE_ID=N` в `[env:esp8266]` (или переопределить в `user_local.ini`).
  Переопределение работает, только если `#define DEVICE_ID ...` в вашем `a_def_devc.h` обёрнут в
  `#ifndef DEVICE_ID ... #endif`: иначе строка `#define DEVICE_ID N` из файла перекрывает флаг сборки (и появится
  предупреждение о переопределении макроса). В шаблоне из `public.zip` обёртки нет — добавьте её.
- Все env собирают одну и ту же папку скетча и один и тот же `a_def_devc.h`, но каждый env передаёт свой номер
  профиля (`-DDEVICE_ID=N`) и вариант платы (`-DBOARD_MINI=1` для mini/supermini): переключение env меняет
  и целевую плату/чип, и активную секцию профиля (`DEVICE_ID`), и набор пинов classic/mini. Если плата другого
  чипа — выбирайте env этого чипа (профиль 9 для C3, 10 для C5, 11 для C6 и т.д.), а не только `board`.
- `lib_ignore` для ESP32 **обязательно** содержит `ESPAsyncUDP`: библиотека только для ESP8266 (`user_interface.h`),
  а при `USE_E131 1` LDF видит `#include <ESPAsyncUDP.h>` в `ESPAsyncE131.h` и тянет её в сборку ESP32 →
  `fatal error: user_interface.h: No such file or directory`. В ветке ESP32 тот же заголовок включает `AsyncUDP.h`
  из ядра.

## 5. Сборка и прошивка

VSCode: в левой панели PlatformIO выбрать нужный профиль в переключателе Project Environment Switcher
(или в `platformio.ini` поставить его в `default_envs`), затем кнопка "Build" (галочка) — сборка,
"Upload" (стрелка вправо) — прошивка, "Serial Monitor" — монитор порта (115200).

Терминал (в VSCode "Terminal -> New Terminal" или обычный cmd/PowerShell в корне проекта):

```text
pio run                      # сборка профилей из default_envs (сейчас это esp32)
pio run -e esp32             # ESP32-WROOM-32 (classic ESP32), профиль 6
pio run -e esp32s2           # ESP32-S2 classic (NodeMCU-32S2), профиль 7
pio run -e esp32s2_mini      # ESP32-S2 mini (LOLIN S2 mini), профиль 7
pio run -e esp32s3           # ESP32-S3 Dev Module, профиль 8
pio run -e esp32s3_mini      # ESP32-S3 mini (LOLIN S3 mini), профиль 8
pio run -e esp32c3           # ESP32-C3 classic (ESP32-C3-DevKitM-1), профиль 9
pio run -e esp32c3_mini      # ESP32-C3 Supermini (Nologo), профиль 9
pio run -e esp32c5           # ESP32-C5-DevKitC-1, профиль 10
pio run -e esp32c5_mini      # ESP32-C5 mini/supermini, профиль 10
pio run -e esp32c6           # ESP32-C6-DevKitC-1, профиль 11
pio run -e esp32c6_mini      # ESP32-C6 Supermini (MakerGO), профиль 11
pio run -e esp32s3_zero      # ESP32-S3-Zero (Waveshare), профиль 8
pio run -e esp32c6_zero      # ESP32-C6-Zero (Waveshare), профиль 11
pio run -e esp32c3_xiao      # XIAO ESP32-C3 (Seeed), профиль 9
pio run -e esp32c5_xiao      # XIAO ESP32-C5 (Seeed), профиль 10
pio run -e esp32c6_xiao      # XIAO ESP32-C6 (Seeed), профиль 11
pio run -e esp8266           # ESP8266 (Wemos D1 mini), профиль 0
pio run -e esp32 -t upload   # прошивка (аналогично для любого другого env)
pio run -e esp32 -t uploadfs # загрузка файловой системы LittleFS из firmware/LedPanelWiFi_v1.14/data
pio device monitor           # монитор порта (остановить — Ctrl+C)
```

Результаты сборки лежат в папке `.pio/build/<env>/` (`firmware.bin`, `firmware.elf`, `littlefs.bin`) — папка `.pio`
в git не хранится.

## 6. Локальные переопределения (`user_*.ini`)

Опция `extra_configs = user_*.ini` в секции `[platformio]` подключает локальные файлы, которых нет в git
(шаблон `user_*.ini` есть в `.gitignore`). В них удобно держать то, что зависит от конкретного компьютера/платы,
не меняя `platformio.ini`, например порт прошивки:

```ini
[env:esp32]
upload_port = COM5
```

## 7. Первая сборка и библиотеки

- Первая сборка скачивает платформу (`espressif32 9.0.0` — Arduino core 4.0.0, `espressif8266 4.2.1` — Arduino core
  3.1.2), тулчейны, библиотеки и — для S2/S3/C3/C5/C6 — дополнительные пакеты прекомпилированных libs
  (`framework-arduinoespressif32-esp32s2-libs`, `...-esp32s3-libs`, `...-esp32c3-libs`, `...-esp32c5-libs`,
  `...-esp32c6-libs`) в папку `~/.platformio`. Это несколько сотен
  мегабайт и занимает время; последующие сборки идут с кэшем.
- Библиотеки из Arduino Library Manager для сборки через PlatformIO ставить не нужно — все зависимости, кроме
  авторских из папки `libraries` проекта, перечислены в `lib_deps` файла `platformio.ini` (FastLED 3.10.10,
  AsyncTCP 3.6.1 / ESPAsyncTCP 2.0.0, ArduinoJson 6.x).
- **ESP Async Web Server берётся из папки `libraries` проекта — архив `libraries/ESPAsyncWebServer.zip`**
  (`lib_deps = file://libraries/ESPAsyncWebServer.zip`), это версия 3.12.1 с патчем `src/WebResponses.cpp`
  (описание — `PATCHES.md` внутри архива). **Из менеджера библиотек (реестра PlatformIO и Arduino Library Manager)
  его ставить нельзя**: там версия без патча, в ней при параллельной загрузке файлов Web-интерфейса ответ
  обрывается (`net::ERR_CONTENT_LENGTH_MISMATCH` на части `.js`/`.woff2`).

## 8. Статистика сборок по контроллерам (2026-12-26)

PlatformIO Core 6.2.0, `espressif32 9.0.0` (Arduino core 4.0.0), `espressif8266 4.2.1` (Arduino core 3.1.2),
профили 0 и 6..11, разметка `esp32_4MiB_noota.csv` (app 2 МБ), у ESP8266 — `eagle.flash.4m2m.ld` (OTA-слот ~1019 КБ).
Сборки ESP32 — с полным набором аппаратуры профилей 6..11 (`USE_BUTTON`, `USE_SD`, `USE_TM1637`, `USE_MP3`,
`USE_POWER`, `USE_ALARM`, `USE_AUX` = 1), профиль 0 (ESP8266) — как в файле `a_def_devc.h`.

| env | контроллер / профиль | RAM | Flash |
|---|---|---|---|
| `esp32` | ESP32-WROOM-32, профиль 6 | 70 488 / 327 680 (21.5 %) | 1 820 223 / 2 097 152 (86.8 %) |
| `esp32s2` | ESP32-S2 classic (NodeMCU-32S2), профиль 7 | 70 800 / 327 680 (21.6 %) | 1 847 984 / 2 097 152 (88.1 %) |
| `esp32s2_mini` | ESP32-S2 mini (LOLIN S2 mini), профиль 7 | 103 456 / 327 680 (31.6 %) | 1 914 024 / 2 097 152 (91.3 %) |
| `esp32s3` | ESP32-S3 Dev Module, профиль 8 | 74 204 / 327 680 (22.6 %) | 1 897 655 / 2 097 152 (90.5 %) |
| `esp32s3_mini` | ESP32-S3 mini (LOLIN S3 mini), профиль 8 | 74 288 / 327 680 (22.7 %) | 1 900 639 / 2 097 152 (90.6 %) |
| `esp32c3` | ESP32-C3 classic, профиль 9 | 56 260 / 327 680 (17.2 %) | 1 867 246 / 2 097 152 (89.0 %) |
| `esp32c3_mini` | ESP32-C3 Supermini, профиль 9 | 56 268 / 327 680 (17.2 %) | 1 861 926 / 2 097 152 (88.8 %) |
| `esp32c5` | ESP32-C5-DevKitC-1, профиль 10 | 73 928 / 327 680 (22.6 %) | 2 007 334 / 2 097 152 (95.7 %) |
| `esp32c5_mini` | ESP32-C5 mini/supermini, профиль 10 | 73 928 / 327 680 (22.6 %) | 2 007 350 / 2 097 152 (95.7 %) |
| `esp32c6` | ESP32-C6-DevKitC-1, профиль 11 | 67 680 / 327 680 (20.7 %) | 1 986 376 / 2 097 152 (94.7 %) |
| `esp32c6_mini` | ESP32-C6 Supermini (MakerGO), профиль 11 | 67 680 / 327 680 (20.7 %) | 1 986 416 / 2 097 152 (94.7 %) |
| `esp8266` | ESP8266 (Wemos D1 mini), профиль 0 | 45 308 / 81 920 (55.3 %) | 780 009 / 1 044 464 (74.7 %) |

- Запас по Flash самый маленький у ESP32-C5 (95.7 %, ~90 КБ) и ESP32-C6 (94.7 %, ~111 КБ), у ESP32-S2 mini — 91.3 %.
- ESP8266 (профиль 0): RAM 55.3 %, Flash 74.7 % — полный набор аппаратуры в профиле 0 не включается.