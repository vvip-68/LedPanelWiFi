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
- Профиль устройства выбирается строкой `#define DEVICE_ID N`; объявление стоит обернуть в
  `#ifndef DEVICE_ID ... #endif`, чтобы номер профиля можно было переопределить флагом сборки `-DDEVICE_ID=N`
  (это нужно для env `esp8266`, см. раздел 4). Далее активна ровно одна секция `#if (DEVICE_ID == N) ... #endif`.
  Если номер не совпал ни с одной секцией — компиляция прерывается сообщением
  `#error Нет определения параметров для указанного DEVICE_ID` (в конце файла).
- В примере из `public.zip` приведены образцы профилей для ESP8266 и ESP32 — это шаблон для копирования:
  добавьте нужное количество секций `#if (DEVICE_ID == N) ... #endif` под свои устройства и перечислите их
  в комментарии рядом с `#define DEVICE_ID`.
- Внутри секции `DEVICE_ID` настройки разделены по микроконтроллеру:
  - `#if defined(ESP8266)` — Wemos D1 mini / NodeMCU (пины и параметры ESP8266);
  - `#if defined(ESP32)` + `#if (CONFIG_IDF_TARGET_ESP32)` / `_ESP32S2` / `_ESP32S3` / `_ESP32C3` / `_ESP32C5` — только блоки
    пинов (`LED_PIN`, `PIN_BTN`, `SRX`, `STX`, `POWER_PIN`, `ALARM_PIN`, `AUX_PIN`). Остальные параметры (матрица,
    `USE_*`) в этой секции общие для всех чипов ESP32.
- Поэтому **ветка пинов выбирается автоматически по целевому чипу сборки** (`CONFIG_IDF_TARGET_xxx` определяется
  ядром): один и тот же профиль `DEVICE_ID` собирается и под ESP32-WROOM-32, и под S2, S3, C3, C5 — каждый раз
  с пинами из своей ветки (если в секции профиля эти ветки есть). Менять `platformio.ini` при смене платы ESP32
  не нужно — достаточно выбрать соответствующий env (см. раздел 4).

### Ключи и пароли (`a_def_pass.h`)

- `NETWORK_SSID`, `NETWORK_PASS`, `OWM_WEATHER_API_KEY` берутся из `firmware/LedPanelWiFi_v1.14/a_def_pass.h`
  (файл локальный, в репозиторий не входит; подключается в `a_def_hard.h`, строка 84). Файл делает `#undef`
  и задаёт свои значения, поэтому значения по умолчанию из `a_def_soft.h` (`"your-ssid"`, `"your-password"` —
  строки 20-25, пример ключа — строки 480-483) не используются.
- В примере из `public.zip`: `NETWORK_SSID "your-ssid"`, `NETWORK_PASS "your-pass"` и пример ключа
  `OWM_WEATHER_API_KEY` — замените их на свои (ключ OpenWeatherMap бесплатно выдаётся на openweathermap.org).
- `WBT_WEATHER_API_KEY` (WeatherBit.io) в шаблоне из `public.zip` отсутствует и в текущей прошивке не используется —
  если он остался в вашем файле, на сборку это не влияет.

## 4. Профили сборки (env) в `platformio.ini`

| env | board PlatformIO | чип / ветка пинов | примечание |
|---|---|---|---|
| `esp32` | `wemos_d1_mini32` | ESP32-WROOM-32, `CONFIG_IDF_TARGET_ESP32` | профиль по умолчанию (`default_envs = esp32`) |
| `esp32s2` | `lolin_s2_mini` | ESP32-S2 (S2 mini), `CONFIG_IDF_TARGET_ESP32S2` | 4 МБ флеш; в board json включены PSRAM и USB CDC для Serial |
| `esp32s3` | `esp32-s3-devkitc-1` | ESP32-S3 (Dev Module), `CONFIG_IDF_TARGET_ESP32S3` | в PlatformIO плата по умолчанию рассчитана на 8 МБ — в env флеш занижен до 4 МБ (`board_upload.flash_size = 4MB`, `board_upload.maximum_size = 4194304`) под разметку `esp32_4MiB_noota.csv`; если у вашей платы 8 МБ — см. ниже |
| `esp32s3_mini` | `lolin_s3_mini` | ESP32-S3 (S3 mini), `CONFIG_IDF_TARGET_ESP32S3` | 4 МБ флеш; в board json включены PSRAM и USB-режим |
| `esp32c3` | `esp32-c3-devkitm-1` | ESP32-C3 (Supermini), `CONFIG_IDF_TARGET_ESP32C3` | для вывода Serial через USB на Supermini добавьте в env `build_flags = -DARDUINO_USB_MODE=1 -DARDUINO_USB_CDC_ON_BOOT=1` |
| `esp32c5` | `esp32-c5-devkitc-1` | ESP32-C5 (DevKitC-1), `CONFIG_IDF_TARGET_ESP32C5` | 4 МБ флеш, 320 КБ RAM; сборка проверена только на компиляцию — ветка пинов C5 в `a_def_devc.h` на железе не проверялась (в шаблоне `a_def_devc.h` из `public.zip` ветки C5 нет — её нужно добавить в секцию своего профиля, иначе `LED_PIN` не определён); Serial идёт на UART0 (GPIO11/GPIO12), для вывода через USB добавьте `-DARDUINO_USB_CDC_ON_BOOT=1` |
| `esp8266` | `d1_mini` | ESP8266 (Wemos D1 mini), профиль `DEVICE_ID 0` через `-DDEVICE_ID=0` | номер профиля задан флагом сборки — поменяйте его на свой (в секции этого профиля должна быть ветка `#if defined(ESP8266)`) |

### Если плата ESP32-S3 у вас с 8 МБ флеш (env `esp32s3`)

Плата `esp32-s3-devkitc-1` (ESP32S3 Dev Module) в PlatformIO по умолчанию рассчитана на 8 МБ
(`upload.flash_size = 8MB`, `upload.maximum_size = 8388608`), а в `platformio.ini` флеш намеренно занижен
до 4 МБ — под модуль на 4 МБ и разметку `esp32_4MiB_noota.csv` из `[esp32_base]`.

- **Плата S3 с 8 МБ флеш:** уберите из секции `[env:esp32s3]` строки `board_upload.flash_size = 4MB` и
  `board_upload.maximum_size = 4194304` (вернутся значения платы по умолчанию — 8 МБ) либо пропишите явно
  `board_upload.flash_size = 8MB` и `board_upload.maximum_size = 8388608`. Зачем: эти параметры попадают
  в заголовок образа (`esptool elf2image --flash-size`) и в лимит размера при проверке сборки, поэтому они
  должны соответствовать реальному объёму флеш платы.
- **Разметка `esp32_4MiB_noota.csv` при этом остаётся рабочей** — она занимает только первые 4 МБ флеш
  (app0 2 МБ + littlefs 1.94 МБ), остальные 4 МБ просто не используются. Ничего больше менять не нужно.
- **Если хотите задействовать все 8 МБ** — укажите в `[env:esp32s3]` другую разметку, например готовую
  из ядра: `board_build.partitions = default_8MB.csv`. Имя файла из папки
  `framework-arduinoespressif32/tools/partitions` можно писать прямо в `board_build.partitions` —
  PlatformIO сначала ищет файл там, а если не находит, считает путь относительным корня проекта (как
  `esp32_4MiB_noota.csv`). В `default_8MB.csv`: app0/app1 по 0x330000 (3.19 МБ, OTA сохраняется —
  появляется второй слот app1) + spiffs 0x180000 (1.5 МБ). Прошивка (1.8-1.95 МБ) влезает в такой слот с запасом,
  `data` (824 КБ в блоках 4 КБ) — в раздел 1.5 МБ.
- Другие разметки ядра на 8 МБ: подходят `matter_8MB.csv` и `zigbee_zczr_8MB.csv` (app по 0x340000 = 3.25 МБ
  ×2 + spiffs ~1.34 МБ); **не подходят**: `large_spiffs_8MB.csv` (слот app 0x140000 = 1.25 МБ — прошивка
  1.8-1.95 МБ не влезет), `max_app_8MB.csv` (один factory-слот 7.875 МБ, раздела spiffs нет → LittleFS не
  смонтируется и веб-интерфейс не заработает), `default_ffat_8MB.csv` / `large_ffat_8MB.csv` (FATFS вместо
  spiffs — `LittleFS.begin()` без метки монтирует только раздел подтипа spiffs). Свою разметку кладите
  CSV-файлом в корень проекта и указывайте её имя в `board_build.partitions`.
- Для платы `esp32s3_mini` (LOLIN S3 Mini) ничего менять не нужно — это модуль на 4 МБ, env уже под него.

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
- Все env собирают одну и ту же папку скетча и один и тот же `a_def_devc.h`: переключение env меняет только
  целевую плату/чип, но не профиль устройства. Параметры матрицы и `USE_*` берутся из активной секции `DEVICE_ID`.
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
pio run                      # сборка профилей из default_envs
pio run -e esp32             # сборка для ESP32-WROOM-32
pio run -e esp32s2           # сборка для ESP32-S2 mini (LOLIN S2 mini)
pio run -e esp32s3           # сборка для ESP32-S3 Dev Module
pio run -e esp32s3_mini      # сборка для ESP32-S3 mini (LOLIN S3 mini)
pio run -e esp32c3           # сборка для ESP32-C3
pio run -e esp32c5           # сборка для ESP32-C5
pio run -e esp8266           # сборка для ESP8266 (DEVICE_ID 0)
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
  3.1.2), тулчейны, библиотеки и — для S2/S3/C3/C5 — дополнительные пакеты прекомпилированных libs
  (`framework-arduinoespressif32-esp32s2-libs`, `...-esp32s3-libs`, `...-esp32c3-libs`, `...-esp32c5-libs`)
  в папку `~/.platformio`. Это несколько сотен
  мегабайт и занимает время; последующие сборки идут с кэшем.
- Библиотеки из Arduino Library Manager для сборки через PlatformIO ставить не нужно — все зависимости, кроме
  авторских из папки `libraries` проекта, перечислены в `lib_deps` файла `platformio.ini` (FastLED 3.10.10,
  ESP Async WebServer 3.12.1 с AsyncTCP 3.6.1 / ESPAsyncTCP 2.0.0, ArduinoJson 6.x).
- Известные предупреждения (не ошибки) при сборке: deprecated `send_P`/`beginResponse_P` из ESPAsyncWebServer
  3.12.1, `WS_EVT_PING` в `switch` (`web.ino`), предупреждения FastLED (`FASTLED_OVERCLOCK`, deprecated ledc).

## 8. Проверенные сборки (2026-12-25)

PlatformIO Core 6.2.0, `espressif32 9.0.0` (Arduino core 4.0.0), `espressif8266 4.2.1` (Arduino core 3.1.2),

| env | RAM | Flash |
|---|---|---|
| `esp32` | 68 352 / 327 680 (20.9 %) | 1 772 903 / 2 097 152 (84.5 %) |
| `esp32s2` | 101 136 / 327 680 (30.9 %) | 1 847 360 / 2 097 152 (88.1 %) |
| `esp32s3` | 72 060 / 327 680 (22.0 %) | 1 850 923 / 2 097 152 (88.3 %) |
| `esp32s3_mini` | 72 144 / 327 680 (22.0 %) | 1 853 879 / 2 097 152 (88.4 %) |
| `esp32c3` | 53 908 / 327 680 (16.5 %) | 1 809 490 / 2 097 152 (86.3 %) |
| `esp8266` | 45 276 / 81 920 (55.3 %) | 777 409 / 1 044 464 (74.4 %) |

Дополнительно 2026-12-26 проверена сборка env `esp32c5` (только компиляция, без прошивки): RAM
71 800 / 327 680 (21.9 %), Flash 1 955 860 / 2 097 152 (93.3 %) — прошивка влезает в слот app 2 МБ
разметки `esp32_4MiB_noota.csv`, но запас по flash небольшой.