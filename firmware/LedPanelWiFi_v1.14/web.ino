// --------------- WEB-SERVER CALLBACK ----------------

// Эта страница отображается, если по какой-то причине файловая система не активирована
// например, прошивка загружена, а файлы WebServer`a не загружены или прошивка скомпилирована
// без выделения места под файловую систему
static const char PGindex_page[] PROGMEM = R"===(
<!doctype html><html><head><meta charset="utf-8"><title>Server not active</title><style>
* {margin:0;padding:0;font-family:Arial,Helvetica,sans-serif;}
section {position:relative;width:100%;height:100vh;}
section .box {position:absolute;top:0;left:0;width:100%;height:100%;display:flex;justify-content:center;align-items:center;}
section .box.box2 {background:#7f54ce;clip-path:polygon(0 0,100% 0,100% 50%,0 50%);}
section .box h2 {color:#7f54ce;font-size:6vw;text-align:center;animation:anim 3s ease-in-out infinite;}
section .box.box2 h2 {color:#fff;}
@keyframes anim {0%,45%{transform:translateY(-70%);} 55%,90%{transform:translateY(70%);} 100%{transform:translateY(-70%);}}</style></head>
<body><section><div class="box box1"><h2>Server not active</h2></div><div class="box box2"><h2>Сервер не активен</h2></div></section></body></html>
)===";

void handleNotActive(AsyncWebServerRequest *request) {
  request->send(request->beginResponse(200, F("text/html"), (const uint8_t*)PGindex_page, strlen_P(PGindex_page)));
}

void handleNotFound(AsyncWebServerRequest *request) {
  if (!(spiffs_ok && web_ok)) {
    handleNotActive(request);
    return;
  }

  String message(F("File Not Found\nURI: ")); message += request->url();
  request->send(404, F("text/plain"), message);
  return;
}

// --------------- WEB-SOCKET CALLBACK ----------------

void handleWebSocketMessage(void *arg, uint8_t *data, size_t len, AsyncWebSocketClient *client) {
  if (client == nullptr) return;
  // обрабатываем получаемые сообщения
  AwsFrameInfo *info = (AwsFrameInfo*)arg;
  if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {

    WEB_LOCK();       // AI: docRx - общий объект, доступ к нему сериализуется WEB_LOCK (docTx и отправка - под TX_LOCK, см. SendWebKey)
    docRx.clear();
    DeserializationError error = deserializeJson(docRx, (const char*)data, len);  // deserialize with deep-copy
    if (error) {
      DEBUG(F("Ошибка в JSON: '"));
      DEBUGWR(data, len);
      DEBUG("'; err: ");
      DEBUGLN(error.f_str());

      WEB_UNLOCK();
      return;
    }

    String event(docRx["e"].as<const char*>());
    String command(docRx["d"].as<const char*>());
    WEB_UNLOCK();

    // AI: поток состояния матрицы для страницы "Экран": {e:"scr", d:"1" - вкл, "0" - выкл} (wsScreenSet)
    if (event == "scr") {
      wsScreenSet(client->id(), command == "1");
      return;
    }

    if (event == "cmd" && command.length() > 0) {
      // В одном сообщении может быть несколько команд. Каждая команда начинается с '$' и заканчивается ';'/ Пробелы между ';' и '$' НЕ допускаются.
      command.replace("\n", "~");
      command.replace(";$", "\n");
      uint32_t count = CountTokens(command, '\n');
      String cmd; cmd.reserve(IN_CMD_SIZE);

      for (uint16_t i = 1; i <= count; i++) {

        cmd = GetToken(command, i, '\n');
        cmd.replace('~', '\n');
        cmd.trim();

        // (2) Отсечь пустые и вырожденные токены ДО восстановления '$' / ';'
        if (cmd.length() == 0) continue;
        if (cmd == "$" || cmd == ";") continue;

        // После разделения команд во 2 и далее строке '$' (начало команды) удален - восстановить
        if (cmd.charAt(0) != '$') {
          cmd = '$' + cmd;
        }
        // После разделения команд ';' (конец команды) удален - восстановить.
        // Команда '$6 ...' (запрос параметров) не имеет ';' — не восстанавливать.
        if (!cmd.endsWith(";") && !cmd.startsWith("$6")) { // (3) было cmd.charAt(1) != '6'
          cmd += ';';
        }
        if (cmd.length() > 0) {
          // Команду запроса параметров '$6 7|' в очередь не помещать.
          // Сразу по приходу - разобрать ключи и поместить их в список запрошенных ключей
          if (cmd.startsWith("$6 7|")) {
            // Команда запроса может прийти с завершающей ';' ("$6 7|FM|UP;") - снять её до разбора ключей,
            // иначе ';' попадает в имя последнего ключа и запрошенный параметр не отправляется на сервер
            if (cmd.endsWith(";")) cmd.remove(cmd.length() - 1);
            // "$6 7|FM|UP" - эта команда используется в качестве ping, посылается каждые 30 секунд,
            // её выводить не нужно, чтобы не забивать вывод в лог
            if (cmd != "$6 7|FM|UP") {
              DEBUG(F("WEB пакет размером "));
              DEBUGLN(cmd.length());
              DEBUG(F("<-- "));
              DEBUGLN(cmd);
              // При поступлении каждой команды вывести в консоль информацию о свободной памяти
              printMemoryInfo();
            }
            // Добавить ключи в список изменившихся параметров, чьи новые значения необходимо отправить на сервер
            cmd.replace("$6 7|","");
            cmd.replace(' ','|');
            int16_t pos_start = 0;
            int16_t pos_end = cmd.indexOf('|', pos_start);
            int16_t len = cmd.length();
            String key; key.reserve(6);
            if (pos_end < 0) pos_end = len;
            while (pos_start < len && pos_end >= pos_start) {
              if (pos_end > pos_start) {
                key = cmd.substring(pos_start, pos_end);
                if (key.length() > 0) addKeyToChanged(key);
              }
              pos_start = pos_end + 1;
              pos_end = cmd.indexOf('|', pos_start);
              if (pos_end < 0) pos_end = len;
            }
          } else {
            // Поместить пришедшую команду в очередь обработки
            WEB_LOCK();
            bool queued = queueLength < QSIZE_IN;
            if (queued) {
              cmdQueue[queueWriteIdx++] = cmd;
              if (queueWriteIdx >= QSIZE_IN) queueWriteIdx = 0;
              queueLength++;
            }
            WEB_UNLOCK();
            if (!queued) {
              DEBUG(F("Переполнение очереди входящих команд - ")); DEBUG(QSIZE_IN); DEBUG(F("; ")); DEBUGLN(cmd);
              printMemoryInfo();
            }
          }
        }
      }
    }
  }
}

// --------------- WEB-SOCKET LIVENESS (AI) ---------------

// AI: контроль живости WebSocket-клиентов на уровне протокола (ping/pong).
// Библиотека ESPAsyncWebServer 3.12.1 сама отвечает на входящий ping (WS_EVT_PING), а pong со своим
// служебным payload (AWSC_PING_PAYLOAD, 22 Б) в onEvent не передаёт, поэтому своего pong-ответа
// сервер не видит. Для проверки живости шлём свой ping с коротким payload WS_PING_PAYLOAD: клиент
// (браузер) обязан ответить pong с тем же payload - он приходит в onEvent как WS_EVT_PONG и
// обновляет lastSeen. Клиент, от которого дольше WS_PING_TIMEOUT_MS нет ни данных, ни pong,
// считается «мёртвым» (пропал WiFi, а TCP-соединение так и не закрылось) и закрывается: слот
// WebSocket освобождается, рассылка состояния не тратит на него память.

#define WS_LIVENESS_MAX DEFAULT_MAX_WS_CLIENTS      // AI: ёмкость таблицы живости - как лимит клиентов библиотеки (8 ESP32 / 4 ESP8266)

static const uint8_t WS_PING_PAYLOAD[] = { 'L', 'P' };   // AI: payload своего ping (не совпадает со служебным 22-байтным payload библиотеки)

struct WsClientLiveness {
  uint32_t id;                              // id клиента AsyncWebSocket; 0 - слот свободен
  uint32_t lastSeen;                        // millis() последней активности клиента (подключение, данные, ping/pong)
  bool screen;                              // AI: клиент запросил поток состояния матрицы (в браузере активна страница "Экран")
};

static WsClientLiveness wsClients[WS_LIVENESS_MAX];   // AI: таблица живости клиентов (без динамической памяти)

// AI: очистить таблицу живости (при инициализации WebSocket)
void wsClientsReset() {
  WEB_LOCK();
  for (uint8_t i = 0; i < WS_LIVENESS_MAX; i++) { wsClients[i].id = 0; wsClients[i].lastSeen = 0; wsClients[i].screen = false; }
  WEB_UNLOCK();
}

// AI: отметить активность клиента (подключение, входящие данные, ping/pong); новый клиент занимает свободный слот
void wsClientTouch(uint32_t id) {
  if (id == 0) return;
  uint32_t now = millis();
  WEB_LOCK();
  for (uint8_t i = 0; i < WS_LIVENESS_MAX; i++) {
    if (wsClients[i].id == id) { wsClients[i].lastSeen = now; WEB_UNLOCK(); return; }
  }
  for (uint8_t i = 0; i < WS_LIVENESS_MAX; i++) {
    if (wsClients[i].id == 0) { wsClients[i].lastSeen = now; wsClients[i].screen = false; wsClients[i].id = id; WEB_UNLOCK(); return; }
  }
  WEB_UNLOCK();       // AI: таблица переполнена - клиент не отслеживается (лимит клиентов контролирует библиотека)
}

// AI: убрать клиента из таблицы живости (отключение)
void wsClientRemove(uint32_t id) {
  if (id == 0) return;
  WEB_LOCK();
  for (uint8_t i = 0; i < WS_LIVENESS_MAX; i++) {
    if (wsClients[i].id == id) { wsClients[i].id = 0; wsClients[i].lastSeen = 0; wsClients[i].screen = false; break; }
  }
  WEB_UNLOCK();
}

// AI: периодическая проверка живости WebSocket-клиентов; вызывается из loop() после ws.cleanupClients().
// Раз в WS_PING_PERIOD_MS шлёт ping каждому отслеживаемому клиенту, а молчащего дольше WS_PING_TIMEOUT_MS
// закрывает (ws.close -> кадр закрытия -> WS_EVT_DISCONNECT -> слоты освобождаются).
// Вызовы ws.ping()/ws.close() выполняются вне WEB_LOCK(): внутри они берут блокировку списка клиентов
// библиотеки, поэтому удержание WEB_LOCK привело бы к взаимной блокировке задач (loop и async_tcp).
void wsPingTick() {
  static uint32_t lastPingTick = 0;

  uint32_t now = millis();
  if ((uint32_t)(now - lastPingTick) < WS_PING_PERIOD_MS) return;
  lastPingTick = now;

  uint32_t pingIds[WS_LIVENESS_MAX];
  uint32_t closeIds[WS_LIVENESS_MAX];
  uint8_t pingCount = 0;
  uint8_t closeCount = 0;

  WEB_LOCK();
  now = millis();       // AI: время берётся под мьютексом - lastSeen из wsClientTouch() (задача async_tcp) не окажется "в будущем"
  for (uint8_t i = 0; i < WS_LIVENESS_MAX; i++) {
    if (wsClients[i].id == 0) continue;
    if ((uint32_t)(now - wsClients[i].lastSeen) >= WS_PING_TIMEOUT_MS) {
      closeIds[closeCount++] = wsClients[i].id;
      wsClients[i].id = 0;                  // AI: слот свободен сразу; WS_EVT_DISCONNECT вызовет wsClientRemove() вхолостую
      wsClients[i].lastSeen = 0;
      wsClients[i].screen = false;
    } else {
      pingIds[pingCount++] = wsClients[i].id;
    }
  }
  WEB_UNLOCK();

  for (uint8_t i = 0; i < closeCount; i++) {
    DEBUG(F("WebSocket клиент #")); DEBUG((unsigned int)closeIds[i]);
    DEBUGLN(F(" не отвечает - соединение закрыто"));
    ws.close(closeIds[i], 1001, "ping timeout");
  }
  for (uint8_t i = 0; i < pingCount; i++) {
    // AI: ping не отправлен - клиента уже нет в списке библиотеки, освободить слот таблицы
    if (!ws.ping(pingIds[i], WS_PING_PAYLOAD, sizeof(WS_PING_PAYLOAD))) wsClientRemove(pingIds[i]);
  }
}

// --------------- WEB-SOCKET SCREEN STREAM (AI) ---------------

// AI: поток состояния матрицы в Web-интерфейс (страница "Экран").
// Браузер при активации страницы "Экран" шлёт {e:"scr", d:"1"}, при уходе со страницы - {e:"scr", d:"0"}
// (флаг screen у клиента в таблице живости wsClients). Кадры отправляются из FastLEDshow() -> wsScreenTick():
// бинарное WebSocket-сообщение [ширина, высота, R,G,B ...] в логическом порядке (по строкам, сверху вниз).
// Пока ни один клиент не запросил поток, wsScreenTick() выходит сразу - матрица рисуется как обычно.

#define WS_SCREEN_FRAME_INTERVAL_MS 50     // AI: не чаще 20 кадров/с (для E1.31 - E131_FRAME_DELAY = 20 мс)
#if defined(ESP8266)
// AI: на ESP8266 буферы lwIP малы (5 TCP PCB / 10 сегментов) и куча ~16-19 КБ: кадр 32x16 - 1538 Б,
// AI: поэтому реже (10 кадров/с) и только когда очередь клиента пуста (см. queueLen в wsScreenTick)
#undef WS_SCREEN_FRAME_INTERVAL_MS
#define WS_SCREEN_FRAME_INTERVAL_MS 100
#endif

static uint32_t wsScreenLastFrame = 0;     // AI: millis() последнего отправленного кадра
// AI: постоянного буфера кадра нет: кадр собирается прямо в разделяемом буфере библиотеки
// AI: (AsyncWebSocketSharedBuffer = std::shared_ptr<std::vector<uint8_t>>) - один на всех зрителей
#define WS_SCREEN_HEAP_RESERVE 2048        // AI: запас кучи сверх размера кадра (vector, shared_ptr, служебное)

// AI: включить/выключить поток для клиента (вызывается из handleWebSocketMessage по событию "scr")
void wsScreenSet(uint32_t id, bool on) {
  if (id == 0) return;
  WEB_LOCK();
  for (uint8_t i = 0; i < WS_LIVENESS_MAX; i++) {
    if (wsClients[i].id == id) { wsClients[i].screen = on; WEB_UNLOCK(); return; }
  }
  if (on) {
    // AI: клиента ещё нет в таблице живости (событие пришло раньше регистрации) - занять свободный слот
    for (uint8_t i = 0; i < WS_LIVENESS_MAX; i++) {
      if (wsClients[i].id == 0) {
        wsClients[i].id = id;
        wsClients[i].lastSeen = millis();
        wsClients[i].screen = true;
        WEB_UNLOCK();
        return;
      }
    }
  }
  WEB_UNLOCK();
}

// AI: собрать id клиентов, запросивших поток; возвращает количество
uint8_t wsScreenCollect(uint32_t *ids, uint8_t max) {
  uint8_t n = 0;
  WEB_LOCK();
  for (uint8_t i = 0; i < WS_LIVENESS_MAX && n < max; i++) {
    if (wsClients[i].id != 0 && wsClients[i].screen) ids[n++] = wsClients[i].id;
  }
  WEB_UNLOCK();
  return n;
}

// AI: отправить кадр состояния матрицы всем клиентам, запросившим поток (вызывается из FastLEDshow)
void wsScreenTick() {
  if (leds == nullptr || pWIDTH == 0 || pHEIGHT == 0) return;
  if (!ws.count()) return;

  uint32_t ids[WS_LIVENESS_MAX];
  uint8_t n = wsScreenCollect(ids, WS_LIVENESS_MAX);
  if (n == 0) return;

  uint32_t now = millis();
  if ((uint32_t)(now - wsScreenLastFrame) < WS_SCREEN_FRAME_INTERVAL_MS) return;

  // AI: кому кадр можно поставить в очередь - только если предыдущее сообщение уже ушло в сокет:
  // AI: иначе сообщения копятся в очереди библиотеки (на ESP8266 - до 8 x 1538 Б) и съедают всю кучу -> перезагрузка
  uint32_t targets[WS_LIVENESS_MAX];
  uint8_t nt = 0;
  TX_LOCK();    // AI: обращения к ws.* сериализуются с SendWebKey/prepareAndSendMessage (docTx)
  for (uint8_t i = 0; i < n; i++) {
    AsyncWebSocketClient *c = ws.client(ids[i]);
    if (c == nullptr || c->queueLen() > 0) continue;
    targets[nt++] = ids[i];
  }
  TX_UNLOCK();
  if (nt == 0) return;
  wsScreenLastFrame = now;

  // AI: кадр: [W, H] + RGB каждого пикселя (цвет берётся через XY-маппинг матрицы - как на матрице)
  uint16_t need = 2 + (uint16_t)pWIDTH * (uint16_t)pHEIGHT * 3;
  // AI: ws.binary(id, AsyncWebSocketSharedBuffer) заполняет кадр сразу в буфере сообщения
  // AI: (std::vector внутри shared_ptr): копий нет, буфер один на всех зрителей,
  // AI: постоянного буфера кадра в куче не держим. Нет памяти - кадр пропускается (следующий через интервал)
  if (ESP.getFreeHeap() < (int32_t)need + WS_SCREEN_HEAP_RESERVE) return;
  AsyncWebSocketSharedBuffer buf = std::make_shared<std::vector<uint8_t>>(need);

  uint8_t *p = buf->data();
  *p++ = pWIDTH;
  *p++ = pHEIGHT;
  // AI: счётчик строк знаковый: с uint8_t условие y >= 0 всегда истинно (0 -> 255) - цикл не завершается
  for (int16_t y = (int16_t)pHEIGHT - 1; y >= 0; y--) {   // AI: верхняя строка матрицы - первый ряд в кадре (как на матрице)
    for (uint8_t x = 0; x < pWIDTH; x++) {
      uint32_t c = getPixColorXY((int8_t)x, (int8_t)y);
      *p++ = (uint8_t)(c >> 16);
      *p++ = (uint8_t)(c >> 8);
      *p++ = (uint8_t)(c);
    }
  }

  TX_LOCK();    // AI: отправка сериализуется с SendWebKey/prepareAndSendMessage (docTx и вызовы ws.*)
  for (uint8_t i = 0; i < nt; i++) ws.binary(targets[i], buf);
  TX_UNLOCK();
}

// ----------------------------------------------------

void onEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  if (server == nullptr || client == nullptr) return;
  switch (type) {
    case WS_EVT_CONNECT:
      last_web_client_id = client->id();
      // AI: регистрация клиента в таблице живости и штатный keep-alive библиотеки (в секундах)
      wsClientTouch(last_web_client_id);
      client->keepAlivePeriod((uint16_t)(WS_PING_PERIOD_MS / 1000));
      Serial.printf(PSTR("WebSocket клиент #%u с адреса %s\n"), (unsigned int)last_web_client_id, client->remoteIP().toString().c_str());
      break;
    case WS_EVT_DISCONNECT:
      wsClientRemove(client->id());
      Serial.printf(PSTR("WebSocket клиент #%u отключен\n"), (unsigned int)client->id());
      break;
    case WS_EVT_DATA:
      wsClientTouch(client->id());    // AI: любые данные от клиента - признак жизни соединения
      handleWebSocketMessage(arg, data, len, client);
      break;
    case WS_EVT_PING:
      wsClientTouch(client->id());    // AI: входящий ping (библиотека отвечает pong сама) - признак жизни соединения
      break;
    case WS_EVT_PONG:
      wsClientTouch(client->id());    // AI: pong на наш ping (WS_PING_PAYLOAD) - признак жизни соединения
      break;
    case WS_EVT_ERROR: {
      // AI: ошибка WebSocket-соединения (библиотека сообщает о ней при коде причины > 1001) - вывести в лог
      uint16_t reason = (arg != nullptr) ? *(const uint16_t*)arg : 0;
      DEBUG(F("WebSocket клиент #")); DEBUG((unsigned int)client->id());
      DEBUG(F(" ошибка, код ")); DEBUG((unsigned int)reason);
      if (data != nullptr && len > 0) { DEBUG(F(": ")); DEBUGWR(data, len); }
      DEBUGLN();
      break;
    }
  }
}

// ----------------------------------------------------

void initWebSocket() {
  InitializeQueues();
  wsClientsReset();                 // AI: очистить таблицу живости WebSocket-клиентов
  ws.onEvent(onEvent);
  server.addHandler(&ws);
}

void SendWeb(const String& message, const String& topic) {
  if (!ws.count()) return;      // AI: реальное число WS-клиентов библиотеки (свой счётчик не ведётся - он расходился)

  prepareAndSendMessage(message, topic);
}

void SendWebError(const String& message) {
  SendWebKey("ER", message);
}

void SendWebInfo(const String& message) {
  SendWebKey("NF", message);
}

static void SendWebKeyLocked(const String& key, const String& value) {
  String topic(TOPIC_STT);
  String out;

  // Если key - ключ с возможно большим значением - отправлять как готовый json-объект
  // Если key - обычный ключ - удалить начальную и конечную фигурные скобки - тогда это будет
  // просто составная часть для накопительного объекта json
  #if defined(MAX_BUFFER_SIZE)
    uint16_t max_part_len = MAX_BUFFER_SIZE - 49;                  // <-- ??? должно быть нечетным, иначе почему-то substring(0,max_part_len) рвет UTF8 строку посреди символа и 1-я часть строки в конце получает "обрубок"
  #else
    uint16_t max_part_len = 511;                                   // <-- ??? должно быть нечетным, иначе почему-то substring(0,max_part_len) рвет UTF8 строку посреди символа и 1-я часть строки в конце получает "обрубок"
  #endif
                                                                   //         с нераспознаваемым символом на конце, вторая часть - "обрубок" с нераспазноваемым символом в начале. Потом такая строка упаковывается в JSON
                                                                   //         принимая которую WebSocket говорит что фрейм не может быть распознан как UTF8 текст и рвет соединение Web-сокета,
                                                                   //         что в логе браузера - постоянные "клиент был отключен" и все новые и новые попытки переподключения
  // Топик сообщения - основной топик плюс ключ (имя параметра)
  if (value.length() <= max_part_len) {
    // Значение все целиком влазит в буфер - отправляем за раз всю строку
    docTx.clear();
    docTx[key] = value;
    serializeJson(docTx, out);
    docTx.clear();
    prepareAndSendMessageLocked(out, topic);
  } else {
    // Значение не влазит в буфер отправки - отправляем частями
    // Первая часть в начале имеет фразу `!`, следуюшие части кроме последней начинаются с "`>`", последняя часть - `#`
    bool first = true;
    String str(value);
    String tmp; tmp.reserve(max_part_len + 6);
    while (true) {
      if (str.length() <= max_part_len) {
        tmp = "`#`"; tmp += str;                      // `#` - признак окончания незавершенной строки
        docTx.clear();
        docTx[key] = tmp;
        serializeJson(docTx, out);
        docTx.clear();
        prepareAndSendMessageLocked(out, topic);
        out.clear();
        break;
      } else {
        tmp = (first ? "`!`" : "`>`");                // '`!`' - признак начала незавершенной строки
        size_t cut = utf8SafeCut(str, max_part_len);
        if (cut == 0) cut = max_part_len; // Защита от битого UTF8
        tmp += str.substring(0, cut);
        docTx.clear();
        docTx[key] = tmp;
        serializeJson(docTx, out);
        docTx.clear();
        prepareAndSendMessageLocked(out, topic);
        out.clear();
        str = str.substring(cut);
        first = false;
      }
    }
  }
}

// AI: обёртка с блокировкой - docTx общий для задач loop и async_tcp (TX_LOCK, не WEB_LOCK: под WEB_LOCK вызов ws.* запрещён, см. a_def_soft.h)
void SendWebKey(const String& key, const String& value) {
  TX_LOCK();
  SendWebKeyLocked(key, value);
  TX_UNLOCK();
}

bool isClosed = false;


bool checkWebDirectory() {

  String directoryName(BASE_WEB);

  DEBUG(F("Папка '"));
  DEBUG(directoryName);

  if (LittleFS.exists(directoryName)) {
    DEBUGLN(F("' обнаружена."));
  } else {
    DEBUGLN(F("' не обнаружена.\n"));
    return false;
  }

  DEBUGLN(F("Cписок файлов web-интерфейса:"));

  String dir_name(directoryName);
  int16_t p = dir_name.lastIndexOf("/");
  if (p >= 0) dir_name = dir_name.substring(p + 1);

  checkWebSubDir(1, directoryName, dir_name);
  DEBUGLN();

  return true;
}

void checkWebSubDir(uint8_t level, const String& full_dir_name, const String& dir_name) {

  uint32_t file_size;
  uint8_t  lvl;
  String file_name; file_name.reserve(25);
  String fs;        fs.reserve(10);
  String sp;        sp.reserve(60);

  DEBUG(padRight(" ", level * 3)); DEBUG('['); DEBUG(dir_name); DEBUGLN(']');

  #if defined(ESP32)
    File folder = LittleFS.open(full_dir_name);
  #else
    Dir  folder = LittleFS.openDir(full_dir_name);
  #endif

  while (true) {

    #if defined(ESP8266)
    ESP.wdtFeed();
    #else
    delay(1);
    #endif

    #if defined(ESP32)
      File entry = folder.openNextFile();
      if (!entry) break;
      file_name = entry.name();
      // Полученное имя файла содержит имя папки (на ESP32 это так, на ESP8266 - только имя файла) - оставить только имя файла
      int16_t p = file_name.lastIndexOf("/");
      if (p >= 0) file_name = file_name.substring(p + 1);
    #else
      if (!folder.next()) break;
      File entry = folder.openFile("r");
      file_name = entry.name();
    #endif

    if (!entry.isDirectory()) {

      file_size = entry.size();
      fs = file_size;
      sp = padRight(" ", (level + 1) * 3); sp += padRight(file_name, 26);
      DEBUG(padRight(sp, 40));
      DEBUGLN(padLeft(fs, 8));

    } else {
      lvl = level + 1;
      String str(full_dir_name); str += '/'; str += file_name;
      if (file_name != "txt") {
        checkWebSubDir(lvl, str, file_name);
      }
    }
    entry.close();
  }
}

/**
 * @brief подготовить и отправить сообщение активным вебсокет-клиентам
 *
 * @param message - строка с телом сообщения
 * @param topic - топик
 */
static void prepareAndSendMessageLocked(const String& message, const String& topic) {

  // здесь создаётся вложенный сериализованный джейсон-объект, некрасиво, но так работает бэкэнд
  docTx.clear();
  docTx["e"] = topic.c_str();    // т.к. объект короткоживущий - создаем через указатель
  docTx["d"] = message.c_str();

  wsSrvSendAll(&ws, docTx);
  docTx.clear();
}

// AI: обёртка с блокировкой - docTx общий для задач loop и async_tcp (TX_LOCK, не WEB_LOCK: под WEB_LOCK вызов ws.* запрещён, см. a_def_soft.h)
void prepareAndSendMessage(const String& message, const String& topic) {
  TX_LOCK();
  prepareAndSendMessageLocked(message, topic);
  TX_UNLOCK();
}

/**
 * @brief serialize JsonVarian data directly to WebSocket buffer and send to ALL clients connected to WS Server
 * функция сериализует объект непосредственно в буфер вебсокет-сервера (если достаточно памяти)
 * и не требует создания промежуточной копии сериализованной строки в памяти
 *
 * @param ws - pointer to ws server instance
 * @param data - json object to send
 */
void wsSrvSendAll(AsyncWebSocket *ws, const JsonVariantConst& data){

  if (!ws->count()) return;   // no client connected, nowhere to send

  size_t length = measureJson(data);
  auto buffer = ws->makeBuffer(length);

  if (!buffer) {
    DEBUGLN(F("Недостаточно памяти для буфера отправки в WebSocket"));
    return;    // not enough mem to send data
  }

  #ifndef YUBOXMOD
    serializeJson(data, (char*)buffer->get(), length);
  #else
    serializeJson(data, (char*)buffer->data(), length);
  #endif

  ws->textAll(buffer);
}

// ----------------------------------------------------
// AI: Отдача статических файлов Web-интерфейса: Cache-Control по типу файла и (на ESP8266) ограничение
// числа одновременных ответов
// ----------------------------------------------------
// Кэширование в браузере (заголовок Cache-Control):
//  - файлы Angular с хешем содержимого в имени (main-XXXXXXXX.js, chunk-XXXXXXXX.js, polyfills-XXXXXXXX.js,
//    styles-XXXXXXXX.css, media/m-XXXXXXXX.woff2, media/w-XXXXXXXX.svg) при пересборке интерфейса не меняются,
//    если не менялось их содержимое, поэтому отдаются с "public, max-age=86400, immutable": браузер берёт их
//    из кэша и не запрашивает устройство (даже при перезагрузке страницы); срок ограничен сутками, чтобы
//    случайно искажённый ответ (обрыв, прокси) не остался в кэше браузера навсегда;
//  - index.html (и "/" - отдаётся default file) и файлы без хеша (favicon.ico, a/i/*, a/l/*, a/txt/*) -
//    "no-cache": браузер хранит копию, но каждый раз проверяет её по ETag (If-None-Match); если файл не менялся,
//    устройство отвечает 304 Not Modified без тела, а после обновления файловой системы (новый mtime/CRC) - 200.
// Штатный AsyncStaticWebHandler задаёт Cache-Control один раз для всех файлов, поэтому заголовок выставляется
// перед каждым ответом по выбранному файлу (путь без .gz лежит в request->_tempObject, его заполняет canHandle()).
//
// ESP8266: в lwIP всего 5 TCP PCB (MEMP_NUM_TCP_PCB) и 10 сегментов (MEMP_NUM_TCP_SEG) на весь чип,
// а браузер (Chrome, Firefox) держит до 6 соединений на сервер и запрашивает файлы Web-интерфейса
// параллельно. ESPAsyncWebServer 3.12.1 при нехватке сегментов (tcp_write -> ERR_MEM) не может дослать
// остаток ответа, но считает ответ завершённым (RESPONSE_END) и в _onAck() закрывает соединение -
// файл приходит обрезанным; вдобавок 5-6 одновременных ответов (буфер ответа ~2.9 КБ на каждый)
// не влезают в свободную кучу ESP8266 (OOM и перезагрузка).
// Поэтому на ESP8266 одновременно отдаётся не более WEB_STATIC_PARALLEL_MAX файлов, а остальные
// запросы придерживаются (request->pause() - штатный механизм продолжения запроса) и отправляются
// по очереди, когда освобождается слот (запрос завершился и клиент отключился - onDisconnect).
// Сам баг библиотеки (RESPONSE_END до того, как буфер ответа слит в сокет) исправлен в форке
// ESPAsyncWebServer из libraries/ESPAsyncWebServer.zip (патч WebResponses.cpp, см. PATCHES.md);
// на ESP8266 очередь остаётся из-за нехватки TCP PCB/сегментов (5/10 на чип) и свободной кучи.

#define WEB_CACHE_IMMUTABLE   "public, max-age=86400, immutable"     // AI: файлы с хешем в имени - кэш на сутки (не на год: защита от "залипания" битого ответа)
#define WEB_CACHE_REVALIDATE  "no-cache"                             // AI: остальные - хранение с проверкой по ETag (304)

#if defined(ESP8266)
#define WEB_STATIC_PARALLEL_MAX 1     // AI: одновременно отдаваемых файлов статики (подобрано и проверено на устройстве)
#define WEB_STATIC_PENDING_MAX  6     // AI: максимум придержанных запросов (по числу TCP PCB lwIP ESP8266 = 5 + запас)
#endif

// AI: есть ли в имени файла хеш содержимого Angular (дефис + 8 букв/цифр перед расширением)
bool webIsHashedAsset(const char *filePath) {
  if (filePath == nullptr) return false;
  const char *name = strrchr(filePath, '/');
  name = (name != nullptr) ? name + 1 : filePath;
  const char *dot = strrchr(name, '.');
  if (dot == nullptr || (dot - name) < 10) return false;
  const char *hash = dot - 8;
  if (hash[-1] != '-') return false;
  for (const char *p = hash; p < dot; p++) {
    char c = *p;
    if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'))) return false;
  }
  return true;
}

class WebStaticHandler;

static WebStaticHandler *g_webStaticHandler = nullptr;

// AI: обёртка над штатным AsyncStaticWebHandler: Cache-Control по выбранному файлу и (ESP8266) очередь отдачи
class WebStaticHandler : public AsyncWebHandler {
  private:
    AsyncStaticWebHandler inner;                    // штатный обработчик статики (serveStatic)
    #if defined(ESP8266)
    uint8_t active = 0;                             // сколько файлов отдаётся в данный момент
    // AI: очередь придержанных запросов - фиксированный массив (std::vector::push_back при нехватке кучи
    // бросает std::bad_alloc -> "Unhandled C++ exception: OOM" и перезагрузка)
    AsyncWebServerRequestPtr pending[WEB_STATIC_PENDING_MAX];
    uint8_t pendingCount = 0;
    #endif

    // AI: выставить Cache-Control по выбранному файлу и отдать запрос штатным обработчиком
    void serve(AsyncWebServerRequest *request) {
      const char *filePath = (const char *)request->_tempObject;   // путь выбранного файла (без .gz), задан canHandle()
      inner.setCacheControl(webIsHashedAsset(filePath) ? WEB_CACHE_IMMUTABLE : WEB_CACHE_REVALIDATE);
      inner.handleRequest(request);
    }

    #if defined(ESP8266)
    void acquire(AsyncWebServerRequest *request) {
      active++;
      request->onDisconnect([]() {
        if (g_webStaticHandler) g_webStaticHandler->onResponseDone();
      });
      serve(request);
    }
    #endif

  public:
    WebStaticHandler(const char *uri, fs::FS &fs, const char *path, const char *cache_control)
      : inner(uri, fs, path, cache_control) {}

    AsyncStaticWebHandler &settings() { return inner; }

    #if defined(ESP8266)
    // Слот освободился - отправить придержанный запрос
    void onResponseDone() {
      if (active > 0) active--;
      while (active < WEB_STATIC_PARALLEL_MAX && pendingCount > 0) {
        AsyncWebServerRequestPtr requestPtr(pending[0]);
        for (uint8_t i = 1; i < pendingCount; i++) pending[i - 1] = pending[i];
        pending[--pendingCount] = AsyncWebServerRequestPtr();
        auto request = requestPtr.lock();
        if (!request) continue;                     // клиент уже отключился, запрос удалён
        acquire(request.get());
      }
    }
    #endif

    bool canHandle(AsyncWebServerRequest *request) const final {
      return inner.canHandle(request);
    }

    void handleRequest(AsyncWebServerRequest *request) final {
      #if defined(ESP8266)
      if (active < WEB_STATIC_PARALLEL_MAX) {
        acquire(request);
      } else if (pendingCount < WEB_STATIC_PENDING_MAX) {
        pending[pendingCount++] = request->pause(); // ответ будет отправлен из onResponseDone()
      } else {
        request->send(503, F("text/plain"), F("Busy"));  // AI: очередь переполнена - вежливый отказ
      }
      #else
      serve(request);
      #endif
    }
};

void setupWebStaticHandler() {
  g_webStaticHandler = new WebStaticHandler("/", LittleFS, BASE_WEB, WEB_CACHE_REVALIDATE);
  if (g_webStaticHandler) {
    g_webStaticHandler->settings().setDefaultFile("index.html");
    #if defined(ESP8266)
    // AI: заголовки запроса занимают ~1-1.5 КБ (у браузера их около десятка), а придержанные запросы
    // ждут своей очереди по 10-20 с. Обработчику статики нужны только If-None-Match / If-Modified-Since
    // (проверка ETag), остальные заголовки запроса освобождаем сразу после разбора запроса.
    // WS-апгрейд (/ws) использует заголовки Sec-WebSocket-*, поэтому он middleware не проходит.
    ws.skipServerMiddlewares();
    AsyncHeaderFreeMiddleware *headerFree = new AsyncHeaderFreeMiddleware();
    if (headerFree) {
      headerFree->keep("If-None-Match");
      headerFree->keep("If-Modified-Since");
      server.addMiddleware(headerFree);
    }
    #endif
    server.addHandler(g_webStaticHandler);
  } else {
    server.serveStatic("/", LittleFS, BASE_WEB)
      .setDefaultFile("index.html")
      .setCacheControl(WEB_CACHE_REVALIDATE);
  }
}

// ============================ Загрузка файлов (POST /) ==============================

// AI: сведения о файловой системе LittleFS (всего/занято байт), true - успешно получены
bool fsGetUsage(size_t & total, size_t & used) {
  total = 0; used = 0;
  #if defined(ESP32)
    total = LittleFS.totalBytes();
    used  = LittleFS.usedBytes();
    return true;
  #else
    FSInfo fs_info;
    if (!LittleFS.info(fs_info)) return false;
    total = fs_info.totalBytes;
    used  = fs_info.usedBytes;
    return true;
  #endif
}

// AI: свободное место в LittleFS (байт)
size_t fsFreeBytes() {
  size_t total, used;
  if (!fsGetUsage(total, used)) return 0;
  return (total > used) ? (total - used) : 0;
}

// AI: допустимо ли имя загружаемого файла: только имя в корне FS, без путей и служебного расширения .part
bool uploadNameValid(const String & name) {
  if (name.length() == 0 || name.length() > UPLOAD_NAME_MAX) return false;
  if (name.indexOf('/') >= 0 || name.indexOf('\\') >= 0 || name.indexOf(':') >= 0) return false;
  if (name.indexOf("..") >= 0) return false;
  if (name.endsWith(UPLOAD_PART_EXT)) return false;
  for (size_t i = 0; i < name.length(); i++) {
    if ((uint8_t)name[i] < 0x20) return false;
  }
  return true;
}

// AI: текст ответа на запрос загрузки по HTTP-коду
const char* uploadMessage(uint16_t code) {
  switch (code) {
    case 200: return "File upload completed!";
    case 409: return "Upload already in progress!";
    case 507: return "Not enough space in file system!";
    default:  return "File save error!";
  }
}

// AI: запомнить код ответа для onRequest (память освободит библиотека вместе с запросом)
void uploadSetResult(AsyncWebServerRequest * request, uint16_t code) {
  if (request->_tempObject) return;            // результат уже задан
  UploadResult * result = (UploadResult *)malloc(sizeof(UploadResult));
  if (result) {
    result->code = code;
    request->_tempObject = result;
  }
}

// AI: прервать активную загрузку: закрыть временный файл, удалить его, освободить состояние
void uploadAbort() {
  if (!upload_state.busy) return;
  upload_state.file.close();
  if (upload_state.partName.length()) LittleFS.remove(upload_state.partName);
  upload_state.partName = "";
  upload_state.total = 0;
  upload_state.owner = nullptr;
  upload_state.busy = false;
}

// AI: обработчик данных загружаемого файла - коллбэк тела запроса для server.on("/", HTTP_POST).
// Библиотека вызывает его на каждый принятый кусок тела запроса; ответ клиенту отправляет onRequest после окончания загрузки.
void uploadChunk(AsyncWebServerRequest * request, String filename, size_t index, uint8_t *data, size_t len, bool final) {
  // Начало загрузки файла (первый кусок данных)
  if (!index) {
    if (upload_state.busy) {
      // Параллельные загрузки не поддерживаются
      if (upload_state.owner == request) {
        // Второй файл в одном запросе - тоже (Web-интерфейс отправляет файлы по одному)
        DEBUGLN(F("Загрузка отклонена: несколько файлов в одном запросе"));
        uploadAbort();
        uploadSetResult(request, 400);
      } else {
        DEBUGLOG(printf_P, PSTR("Загрузка файла '%s' отклонена: предыдущая загрузка еще не завершена\n"), filename.c_str());
        uploadSetResult(request, 409);
      }
      return;
    }

    if (!uploadNameValid(filename)) {
      DEBUGLOG(printf_P, PSTR("Загрузка файла отклонена: недопустимое имя '%s'\n"), filename.c_str());
      uploadSetResult(request, 400);
      return;
    }

    // Проверка свободного места по размеру тела запроса (файл + обвязка multipart).
    // Для запроса без Content-Length размер неизвестен - сработает контроль ошибки записи.
    size_t need = request->contentLength();
    size_t freeBytes = fsFreeBytes();
    if (need > 0 && freeBytes < need + UPLOAD_FS_RESERVE) {
      DEBUGLOG(printf_P, PSTR("Загрузка файла '%s' отклонена: нужно %u байт, свободно %u байт\n"), filename.c_str(), (unsigned int)need, (unsigned int)freeBytes);
      uploadSetResult(request, 507);
      return;
    }

    // Данные пишем во временный файл - целевой файл до успешного завершения не трогаем
    upload_state.partName = "/"; upload_state.partName += filename; upload_state.partName += UPLOAD_PART_EXT;
    upload_state.file = LittleFS.open(upload_state.partName, "w");
    if (!upload_state.file) {
      DEBUGLOG(printf_P, PSTR("Ошибка загрузки файла: '%s' - не удалось открыть '%s'\n"), filename.c_str(), upload_state.partName.c_str());
      upload_state.partName = "";
      uploadSetResult(request, 400);
      return;
    }

    upload_state.owner = request;
    upload_state.startTimer = millis();
    upload_state.total = 0;
    upload_state.busy = true;

    // Обрыв соединения клиентом - закрыть и удалить недописанный файл
    // AI: библиотека (ESPAsyncWebServer 3.x) зовёт onDisconnect и при нормальном завершении запроса (закрытие
    // AI: соединения после ответа), поэтому проверяем владельца: коллбэк прежней загрузки не должен прерывать следующую
    request->onDisconnect([request]() {
      if (upload_state.owner == request) uploadAbort();
    });

    DEBUGLOG(printf_P, PSTR("файл: '%s' - загрузка начата\n"), filename.c_str());
  }

  // Принимаем данные только от запроса-владельца загрузки (отклоненные запросы приходят сюда же)
  if (!upload_state.busy || upload_state.owner != request) return;

  if (len) {
    DEBUGLOG(printf_P, PSTR("файл: '%s' получено %i байт\tвсего: %i\n"), filename.c_str(), len, upload_state.total + len);
    size_t wlen = upload_state.file.write(data, len);
    upload_state.total += wlen;
    if (wlen != len) {
      // Место могло кончиться уже в процессе записи (запрос без Content-Length)
      bool noSpace = fsFreeBytes() < UPLOAD_FS_RESERVE;
      DEBUGLOG(printf_P, PSTR("файл: '%s'. Ошибка записи.\n"), filename.c_str());
      uploadAbort();
      uploadSetResult(request, noSpace ? 507 : 400);
      return;
    }
  }

  if (final) {
    upload_state.file.close();

    // Загруженное имя файла передается от сервера. Стандартное имя 'eeprom_0xXX.hex' могло быть переименовано,
    // чтобы было понятно от какого устройства бэкап. Например dev_lamp.hex. Под этим же именем оно и загрузилось во временный файл
    String dstFile(FS_BACK_STORAGE);
    if (!dstFile.endsWith("/")) dstFile += '/';
    if (filename.endsWith(".hex")) {
      // Реальное имя файла сохраненных настроек должно быть 'eeprom_0xXX.hex', где XX - значение константы версия EEPROM_OK
      // и файл с настройками должен быть размещен в папке '/web/a'.
      dstFile += F("eeprom_0x"); dstFile += IntToHex(EEPROM_OK, 2); dstFile += ".hex";
    } else {
      dstFile += filename;
    }

    // Если файл со старыми настройками есть в папке назначения - удалить его
    bool ok = true;
    if (LittleFS.exists(dstFile)) {
      ok = LittleFS.remove(dstFile);
    }
    // Теперь переносим только что загруженный файл в место постоянного размещения и с новым именем
    if (ok) {
      ok = LittleFS.rename(upload_state.partName, dstFile);
    }

    if (ok) {
      // Всё прошло успешно - отмечаем успешное завершение операции
      uint32_t elapsed = millis() - upload_state.startTimer;
      if (elapsed == 0) elapsed = 1;
      DEBUGLOG(printf_P, PSTR("Загрузка выполнена: %i байт за %.2f сек ( %.2f КБ/сек ).\n"), upload_state.total, elapsed / 1000.0, 1.0 * upload_state.total / elapsed);
      upload_state.partName = "";
      upload_state.total = 0;
      upload_state.owner = nullptr;
      upload_state.busy = false;
      uploadSetResult(request, 200);
      // Обновить сведения о занятом месте в файловой системе
      size_t total, used;
      if (fsGetUsage(total, used)) { spiffs_total_bytes = total; spiffs_used_bytes = used; }
      if (filename.endsWith(".hex")) {
        eeprom_backup = checkEepromBackup();
        addKeyToChanged("EE");
      }
    } else {
      // Ошибка переноса - удаляем временный файл; файл в папке назначения мог быть уже удален
      DEBUGLOG(printf_P, PSTR("файл: '%s'. Ошибка записи.\n"), filename.c_str());
      uploadAbort();
      uploadSetResult(request, 400);
    }
  }
}


// AI: удалить осиротевшие временные файлы загрузки (*.part) в корне FS (после перезагрузки/обрыва питания)
uint16_t cleanupUploadPartFiles() {
  uint16_t removed = 0;
  String name;
  #if defined(ESP32)
    File root = LittleFS.open("/");
    if (!root) return 0;
    File entry = root.openNextFile();
    while (entry) {
      name = entry.name();
      bool isPart = !entry.isDirectory() && name.endsWith(UPLOAD_PART_EXT);
      entry.close();
      if (isPart) {
        if (!name.startsWith("/")) name = String("/") + name;
        if (LittleFS.remove(name)) removed++;
      }
      entry = root.openNextFile();
    }
    root.close();
  #else
    Dir dir = LittleFS.openDir("/");
    while (dir.next()) {
      if (dir.isDirectory()) continue;
      name = dir.fileName();
      if (name.endsWith(UPLOAD_PART_EXT) && LittleFS.remove(name)) removed++;
    }
  #endif
  return removed;
}
