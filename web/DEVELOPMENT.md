# Разработка Web-интерфейса (папка `web/`, Angular 19)

Инструкция по работе с Web-интерфейсом пульта LedPanelWiFi: отладка на компьютере с мгновенным обновлением
страницы, сборка и упаковка для контроллера, загрузка прошивки и файловой системы в устройство.
Команды даны для терминала VSCode (PowerShell) из корня проекта `d:\DIY\Arduino\Projects\LedPanelWiFi`
и для PlatformIO (CLI и IDE).

Текущее реальное устройство: **IP 192.168.0.98**, USB-порт **COM14**
(VID:PID `303A:1001` — встроенный USB Serial/JTAG ESP32-C3 → профиль `DEVICE_ID 6`, env PlatformIO `esp32c3`).

## 0. Что где лежит

| Путь | Назначение |
|---|---|
| `web/src/` | исходники интерфейса: `app/` (компоненты `components/`, сервисы `services/`, модели), `a/` (картинки `i/`, языки `l/`, часовые пояса), `environments/` (настройки окружений), `styles/`, `index.html`, `main.ts` |
| `web/tools/pack-web.mjs` | сборка (`ng build`) → `gzipper` → отбор → перезапись `firmware/LedPanelWiFi_v1.14/data/web` |
| `web/tools/dev-server.mjs` | локальный сервер, отдающий готовую папку `data/web` по правилам прошивки и проксирующий запросы на устройство |
| `web/tools/README.md` | подробности по обоим скриптам, флаги, правила отбора, диагностика |
| `firmware/LedPanelWiFi_v1.14/data/web` | **итог для контроллера** — именно эти файлы попадают в LittleFS командой `uploadfs` |
| `web/dist/browser` | промежуточный результат `ng build` (в git не хранится) |
| `.clinerules/skills/web-ui-pack/SKILL.md` | скилл Cline: сборка и упаковка `data/web` |
| `web/!!!readme!!!` | старая инструкция (WebStorm, ручной `gzipper`) — оставлена для истории, актуальна эта |

## 1. Что нужно один раз установить

- Node.js 20 (проверено на v20.9.0) и npm — для сборки и отладки интерфейса.
- Пакеты интерфейса: один раз в папке `web` выполнить `npm i -f` (папка `web/node_modules` уже создана).
- PlatformIO Core 6.2.0 (`pio` в PATH) и расширение PlatformIO IDE в VSCode — для прошивки и выгрузки файлов;
  установка и настройка описаны в `platformio.md` в корне проекта.

## 2. Два режима отладки

| Режим | Команда (в папке `web`) | Адрес в браузере | Что отдаёт браузеру | Когда нужен |
|---|---|---|---|---|
| **Живая разработка** — Angular dev server (`ng serve`) | `npm start` | http://localhost:4200/ | текущие исходники из `web/src`; на каждое сохранение файла — пересборка (1–2 с) и автоматическая перезагрузка страницы | править интерфейс и сразу видеть результат |
| **Проверка упакованной сборки** — `dev-server.mjs` | `npm run serve:data` | http://localhost:8080/ | `firmware/LedPanelWiFi_v1.14/data/web` (`.gz`, ровно как отдаёт прошивка) | проверить именно то, что уйдёт в контроллер |

В обоих режимах запросы «к устройству» (WebSocket `/ws`, загрузка файлов, получение файлов с устройства)
уходят на **реальный контроллер**, поэтому он должен быть включён и доступен по сети.
Одновременно лучше держать запущенным только один из серверов (прошивка ограничивает число WS-клиентов).

## 3. Живая разработка: `npm start` (это то же, что `ng serve`)

1. В VSCode открыть терминал: меню Terminal → New Terminal (горячая клавиша Ctrl+Shift+&#96; — клавиша
   с обратным апострофом, слева от «1»).
2. Перейти в папку интерфейса:

   ```powershell
   cd d:\DIY\Arduino\Projects\LedPanelWiFi\web
   ```

3. Запустить dev server:

   ```powershell
   npm start            # = ng serve (в WebStorm команда была такая же)
   # варианты: npx ng serve | npm start -- --open (сразу открыть браузер) | npx ng serve --port 4300
   ```

4. Открыть в браузере **http://localhost:4200/** — интерфейс подключится к устройству 192.168.0.98.
5. Править файлы в `web/src/` и сохранять (Ctrl+S): Angular dev server сам пересобирает проект и посылает
   перезагрузку странице (в терминале — `Application bundle generation complete` и
   `Page reload sent to client(s)`). **Никаких `ng build` в процессе правок делать не нужно.**
6. Остановить сервер — Ctrl+C в терминале.

Проверено фактически (Node v20.9.0, Angular 19.0.6): `npm start` поднимает `Local: http://localhost:4200/`;
правка `web/src/environments/environment.ts` → пересборка `[1.281 seconds]` → `Page reload sent to client(s)`.

### Как это устроено

- Страницу, скрипты, стили, картинки и языковые файлы отдаёт компьютер (Angular dev server).
- WebSocket `/ws`, загрузка файлов (`POST /`) и получение файлов с устройства (`getFile()`, например экспорт
  текстов `a/texts.txt`) идут **напрямую на контроллер** по адресу из `web/src/environments/environment.ts` →
  `devHost`. В `websocket.service.ts`: `host = environment.production ? window.location.host : environment.devHost`.
- Кросс-доменные запросы разрешены самим устройством: прошивка добавляет `Access-Control-Allow-Origin: *`
  ко всем ответам, а на `OPTIONS /` отвечает `204` с заголовками
  `Access-Control-Allow-Methods: PUT,POST,GET,OPTIONS` и
  `Access-Control-Allow-Headers: Accept, Content-Type, FileSize` (обработчик `OPTIONS` в
  `LedPanelWiFi_v1.14.ino` — только для пути `/`). Проверено на 192.168.0.98:
  - `WS /ws` с `Origin: http://localhost:4200` → `101 Switching Protocols` (прошивка Origin не проверяет);
  - `OPTIONS /` → `204` с перечисленными заголовками (так браузер спрашивает разрешение на загрузку файла);
  - `GET /a/txt/0` с `Origin` → `200`, `Access-Control-Allow-Origin: *`.
- В dev-режиме `getFile()` **не отправляет** заголовки `Cache-Control`/`Pragma`: они не входят в список
  CORS-безопасных и вызывали бы предварительный `OPTIONS` на `/a/texts.txt`, который прошивка не обрабатывает.
  В production-сборке заголовки остались как были (в `websocket.service.ts` — условие `if (environment.production)`).

### Где что менять, если IP устройства изменится

| Что | Где править | Как |
|---|---|---|
| адрес устройства для живой отладки (`npm start`) | `web/src/environments/environment.ts`, поле `devHost` | заменить `'192.168.0.98'` на новый IP; перезапускать `ng serve` не нужно — страница перезагрузится сама |
| адрес устройства для `dev-server.mjs` | параметр `--device` при запуске (значение по умолчанию — в `web/tools/dev-server.mjs`, строка 52) | `node tools\dev-server.mjs --device 192.168.0.10` или `npm run serve:data -- --device 192.168.0.10` |
| собранный интерфейс на контроллере | менять не нужно | адрес берётся из `window.location.host` — откуда открыта страница |
| собственный адрес контроллера (по умолчанию) | `firmware/LedPanelWiFi_v1.14/a_def_devc.h`, активная секция `DEVICE_ID` (для 6 — строки 1076-1077): `DEFAULT_IP { 192, 168, 0, 100 }`, `GTW 1` | после правки — пересборка и прошивка (`pio run -e esp32c3 -t upload`) |

`DEFAULT_IP` действует при первом запуске (или после сброса настроек); дальше адрес берётся из сохранённых
настроек в EEPROM контроллера — он меняется через Web-интерфейс (вкладка настройки сети). См. комментарий в
`a_def_soft.h:388`: «Статический адрес в локальной сети WiFi по умолчанию при первом запуске. Потом —
загружается из настроек, сохраненных в EEPROM».

### Ограничения режима `ng serve`

- Dev-сборка не совпадает с той, что уходит в контроллер (нет оптимизации, нет `.gz`, другие имена файлов).
  Для проверки «как на устройстве» используйте `pack-web.mjs` + `dev-server.mjs` (разделы 4–5).
- Без включённого устройства страница откроется, но статус будет «нет соединения» (WebSocket переподключается
  каждые 5 с); тексты бегущей строки (`a/txt/N`) берутся с устройства, а не из сборки.
- Каталоги `web/src/a/txt/` (36 текстов) и `web/src/a/f/` (вторая копия шрифта) при упаковке не выгружаются:
  тексты в контроллере лежат в LittleFS `/web/a/txt` и создаются при старте (`InitializeTexts()`), а шрифт
  Material Icons берётся из `media/m-*.woff2`.

## 4. Проверка упакованной сборки: `dev-server.mjs` (`npm run serve:data`)

Нужен, когда надо посмотреть именно тот набор файлов, что лежит в `data/web` (то есть уйдёт в контроллер),
но без выгрузки в устройство.

```powershell
cd d:\DIY\Arduino\Projects\LedPanelWiFi\web
npm run serve:data                                   # http://localhost:8080/ -> устройство 192.168.0.98
node tools\dev-server.mjs --device 192.168.0.10      # другое устройство
node tools\dev-server.mjs --port 8090 --host 0.0.0.0 # другой порт/интерфейс
node tools\dev-server.mjs --no-proxy                 # только статика, без проксирования
```

- Отдаёт файлы из `firmware/LedPanelWiFi_v1.14/data/web` по правилам прошивки: `<путь>.gz` в приоритете
  (`Content-Encoding: gzip`), MIME определяется по имени без `.gz`, `Cache-Control: no-store`,
  `Access-Control-Allow-Origin: *`.
- `/ws`, `POST /` и всё, чего нет локально, проксирует на устройство (`--device`, по умолчанию `192.168.0.98:80`);
  WebSocket — TCP-туннель с подменённым `Host`.
- Так как в сборке адрес берётся из `window.location.host`, работает и нестандартный порт (`localhost:8080`).
- Остановить — Ctrl+C. Это фоновый процесс: для разовой проверки удобнее поднять, посмотреть и закрыть.

Подробности и результаты проверок (13/13 запросов на реальном устройстве) — `web/tools/README.md`.

## 5. Сборка и упаковка для контроллера: `npm run pack:data`

Когда правки в `web/src/` готовы и нужно обновить файлы для устройства:

```powershell
cd d:\DIY\Arduino\Projects\LedPanelWiFi\web
npm run pack:data          # = node tools\pack-web.mjs; ~13 секунд
```

Что происходит: `ng build` (production) → `gzipper compress ./dist` → отбор файлов → перезапись
`firmware/LedPanelWiFi_v1.14/data/web` → самопроверка. Текущий итог сборки: **71 файл, 839 753 байта (~820 КБ)**,
группы `/ 40`, `a 5`, `a/i 19`, `a/l 5`, `media 2`.

Правила отбора (совпадают с тем, как прошивка отдаёт статику через `AsyncStaticWebHandler` с `_tryGzipFirst`):

- остаются только `.gz`-версии файлов; для уже сжатых форматов (`.webp`, `.woff2`) — только сам файл;
- каталоги `a/txt` (36 текстов) и `a/f` (вторая копия шрифта) не выгружаются;
- скрипт падает с ошибкой, если нет `index.html.gz`/`favicon.ico.gz`, попал несжатый файл (кроме `.webp`/`.woff2`),
  попал `.gz` для `.webp`/`.woff2` или попали файлы из `a/txt`/`a/f`.

Полезные флаги:

| Команда | Что делает |
|---|---|
| `node tools\pack-web.mjs --no-build` | без `ng build` — берёт уже собранный `web/dist/browser` |
| `node tools\pack-web.mjs --out ..\.build\web_out` | проверочная упаковка в отдельную папку, `data/web` не трогается |
| `node tools\pack-web.mjs --verbose` | печатает команды и полный список файлов |

После упаковки проверьте изменения в git (коммит — только по отдельному указанию):

```powershell
cd d:\DIY\Arduino\Projects\LedPanelWiFi
git status --short -- firmware/LedPanelWiFi_v1.14/data/web
```

Ожидается: удалённые старые `chunk-*.js.gz` / `main-*.js.gz`, новые `.gz` с другими хешами и изменённый
`index.html.gz` (в нём ссылки на новые хеши).

## 6. Прошивка и файловая система контроллера

Упакованные файлы (`data/web` и всё остальное из `firmware/LedPanelWiFi_v1.14/data`) попадают в контроллер
**отдельно от прошивки** — командой `uploadfs` (образ LittleFS). Прошивка (`.ino`-код) заливается командой
`upload`. При обычной правке только Web-интерфейса прошивку перезаливать не нужно — достаточно `uploadfs`.

Предварительно один раз проверьте связь с платой:

```powershell
cd d:\DIY\Arduino\Projects\LedPanelWiFi
pio device list          # должно быть: COM14, VID:PID 303A:1001 (встроенный USB Serial/JTAG ESP32-C3)
```

### Терминал (PlatformIO Core)

```powershell
cd d:\DIY\Arduino\Projects\LedPanelWiFi

pio run -e esp32c3                      # только собрать прошивку (проверка компиляции)
pio run -e esp32c3 -t upload            # прошить прошивку
pio run -e esp32c3 -t buildfs           # только собрать образ файловой системы (проверка)
pio run -e esp32c3 -t uploadfs          # залить файловую систему (data/web и др.) в контроллер
pio device monitor -p COM14 -b 115200   # смотреть лог устройства (скорость есть в platformio.ini)
```

Порт PlatformIO обычно находит сам по VID:PID; если нет — добавьте `--upload-port COM14` или пропишите порт
в `user_local.ini` (см. ниже).

**Важно про `uploadfs`:** раздел LittleFS перезаписывается целиком. Тексты `a/txt/*` и файлы, загруженные в
устройство через Web-интерфейс, пропадут — прошивка создаст тексты заново при старте (`InitializeTexts()`),
а загруженные файлы придётся загрузить снова. Во время записи ФС устройство недоступно по сети.

### PlatformIO IDE (VSCode, кнопки)

1. Открыть в VSCode корневую папку `d:\DIY\Arduino\Projects\LedPanelWiFi` (там, где `platformio.ini`).
2. Внизу слева, на синей панели PlatformIO, выбрать окружение **`esp32c3`** (или в панели Project Tasks:
   `esp32c3` → General).
3. Кнопки на нижней панели: галочка — **Build**, стрелка — **Upload** (прошивка),
   **Upload Filesystem Image** (загрузка `data`), вилка — **Monitor**, «мусорка» — Clean.
   По умолчанию кнопка Upload шлёт прошивку; `uploadfs` — только отдельной кнопкой/пунктом меню.
4. При необходимости «терминал PlatformIO» (иконка `>_`) открывается там же внизу VSCode.

### Файл `user_local.ini` (локальные настройки, в git не попадает)

В корне рядом с `platformio.ini` (он уже подключён строкой `extra_configs = user_*.ini`):

```ini
[env:esp32c3]
upload_port = COM14
monitor_port = COM14
```

Имя файла должно подходить под маску `user_*.ini`. Удобно также закрепить здесь скорость монитора или
`build_flags` для своей платы. Для ESP32-C3 Supermini при необходимости вывода `Serial` через USB
(вместо UART) добавьте в `build_flags` строки `-DARDUINO_USB_MODE=1 -DARDUINO_USB_CDC_ON_BOOT=1`
(см. комментарий в `platformio.ini`, секция `[env:esp32c3]`).

## 7. Типовой рабочий цикл

**Правка интерфейса (быстрый цикл, устройство на столе):**

1. `cd web` → `npm start` → открыть http://localhost:4200/.
2. Править `web/src/**` → сохранение → страница сама перезагрузилась → проверить результат на устройстве.
3. Когда всё устраивает: Ctrl+C (остановить `ng serve`) → `npm run pack:data` (обновить `data/web`).
4. `cd ..` → `pio run -e esp32c3 -t uploadfs` → обновить страницу в браузере по адресу устройства
   (`http://192.168.0.98/`), возможно с Ctrl+F5 (сбросить кеш браузера).

**Правка прошивки (`.ino`/`.h`):** `pio run -e esp32c3 -t upload` (или кнопка Upload в PlatformIO IDE).

**Только посмотреть упакованную сборку без устройства:** `npm run pack:data` → `npm run serve:data` →
http://localhost:8080/.

## 8. Другие платы и окружения

| Плата | env PlatformIO | `DEVICE_ID` в `a_def_devc.h` |
|---|---|---|
| ESP32-C3 Supermini (текущее устройство, 192.168.0.98) | `esp32c3` | 6 |
| WROOM-32 (Wemos D1 mini32) | `esp32` | 6 |
| ESP32-S2 (Lolin S2 mini) | `esp32s2` | 6 |
| ESP32-S3 / S3 mini | `esp32s3` / `esp32s3_mini` | 6 |
| ESP8266 (Wemos D1 mini) | `esp8266` (`build_flags = -DDEVICE_ID=0`) | 0 (переопределяется флагом) |

Для другой платы замените `-e esp32c3` на нужный env. Сборка всех окружений сразу:
`pio run -e esp32 -e esp32s2 -e esp32s3 -e esp32s3_mini -e esp32c3 -e esp8266`.
Прошивка Web-интерфейса одинакова для всех плат — `data/web` один и тот же.

## 9. Частые проблемы

- **В консоли PowerShell 5.1 русский текст «кракозябрами»** — консоль в cp866; выполните `chcp 65001`
  (файлы и вывод скриптов — UTF-8).
- **`npm start` не стартует / `ng` не найден** — нет `web/node_modules` → в папке `web` выполнить `npm i -f`.
  Если падает по SSL (`self-signed certificate in certificate chain`) — задать
  `$env:REQUESTS_CA_BUNDLE` и `$env:SSL_CERT_FILE` = `.build\certs\bundle.pem` (см. `01-workflow.md`).
- **Порт 4200/8080 занят** — закрыть старый процесс (`Get-NetTCPConnection -LocalPort 4200 -State Listen`)
  или запустить на другом порту: `npx ng serve --port 4300`, `npm run serve:data -- --port 8090`.
- **Страница открылась, но «нет соединения»** — неверный IP в `devHost` (`environment.ts`) или в `--device`
  (`dev-server.mjs`), устройство выключено либо не в той же сети.
- **`pio: команда не найдена`** — PlatformIO не в PATH; используйте кнопки PlatformIO IDE или полный путь
  `C:\Users\AlVa\AppData\Local\Programs\Python\Python311\Scripts\pio.exe`.
- **Не находит плату, просит указать порт** (`Please specify upload_port`) — `pio device list`, затем
  `--upload-port COM14` или `upload_port` в `user_local.ini`.
- **`pio` падает с SSLError при скачивании** — задать
  `$env:REQUESTS_CA_BUNDLE` / `$env:SSL_CERT_FILE` = `.build\certs\bundle.pem` (сертификат Kaspersky).
- **`pack-web.mjs`: «Не найдена папка со статикой»** — не выполнялся `ng build` (уберите `--no-build`) или неверный `--root`.
- **После `uploadfs` пропали тексты/файлы в устройстве** — так и должно быть (раздел перезаписан целиком);
  тексты создаст сама прошивка при старте, загруженные файлы загрузите заново.
- **В браузере старая страница** — Ctrl+F5 (браузер кеширует `.gz`/JS).

Полезные ссылки: `web/tools/README.md` (скрипты упаковки и dev-server, результаты проверок),
`platformio.md` (PlatformIO: установка, env, платы 8/16 МБ), `.clinerules/skills/web-ui-pack/SKILL.md` (скилл Cline).

