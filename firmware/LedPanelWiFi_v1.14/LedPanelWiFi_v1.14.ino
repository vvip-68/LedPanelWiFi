// Гайд по постройке матрицы: https://alexgyver.ru/matrix_guide/
// Страница проекта на GitHub: https://github.com/vvip-68/LedPanelWiFi
// Автор идеи, начальный проект - GyverMatrixBT: AlexGyver Technologies, 2019 (https://alexgyver.ru/gyvermatrixbt/)
// Дальнейшее развитие: vvip-68, 2019-2027
//
// Дополнительные ссылки для Менеджера плат ESP8266 и ESP32 в Файл -> Настройки
// https://raw.githubusercontent.com/esp8266/esp8266.github.io/master/stable/package_esp8266com_index.json
// https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json

#define FIRMWARE_VER F("WiFiPanel v.1.14.2027.0101")

// К СВЕДЕНИЮ -------------------------------------------------------------------------------------------------
//
// Возможное проблемное поведение и вероятные варианты решения описаны
// в самом конце этого комментария в разделе *** Известные проблемы ***
//
// -------------------------------------------------------------------------------------------------------
//
// Внимание!!!
// Проект разрабатывался и тестировался для плат разработчика на базе
//   ESP8266 - 'NodeMCU ESP-12 DevKit v1.0', 'Wemos d1 mini (clone)' с CH340, CH341, CP2102, CH9102 - у них у всех одинаковое назначение пинов
//   ESP32   - 'ESP32-WROOM-32 DevKit' 30,32,38-pin - у них одинаковое назначение пинов, но возможно не все выведены на гребенку
//
// Также микроконтроллер ESP32 представлен на рынке другими наиболее распространенными вариациями ESP32 S2 / S3 / C3 / C5 / С6 и их вариантами mini/supermini/zero
// Эти микроконтроллеры отличаются от WROOM-32/WROVER-32 назначением и доступностью пинов, которые не совпадают с платами на базе ESP32 DevKit
//
// Рабочая комбинация версий ядра и библиотек (сборка проверена для ESP32, ESP32-S2, ESP32-S3, ESP32-C3, ESP32-C5,  ESP32-C6 и ESP8266):
//
// Версия ядра ESP32             - 4.0.0
// Версия ядра ESP8266           - 3.1.2
// Версия FastLED                - 3.10.10
// Версия ESP Async WebServer    - 3.12.1
// Версия Async TCP (ESP32)      - 3.6.1
// Версия ESP Async TCP (ESP8266)- 2.0.0
// Версия ArduinoJson            - 6.21.5
//
// Прошивка для большинства типов плат собирается и с ядром ESP32 2.0.17, описание настроек для него сохранено ниже.
// Скриншоты рекомендуемых настроек для разных типов плат (файлы setitngs-*.png и esp32-*.png) - в корневой папке проекта
// Сборка проекта через PlatformIO (альтернатива Arduino IDE) описана в файле platformio.md в корневой папке проекта
//
// -------------------------------------------------------------------------------------------------------
//
// Для ядра ESP8266 v3.1.2
//   тип микроконтроллера в меню "Инструменты -> Плата" для ESP8266:
//     - для устройств на базе NodeMCU выбирать       -- "NodeMCU 1.0 (ESP12E Module)"
//     - для устройств на базе Wemos d1 mini выбирать -- "LOLIN(WEMOS) D1 mini (clone)"
//
//   Разметка флэш-памяти для ESP8266 задается пунктом меню "Инструменты -> Flash Size"
//   Для платы с 4 МБ флэш-памяти в меню "Flash Size" предлагаются пункты:
//     - "4MB (FS:2MB OTA:~1019KB)"
//     - "4MB (FS:1MB OTA:~1019KB)"
//
// Для ядра ESP32 v2.0.17 / v4.0.0
//   Плата выбирается в меню "Инструменты -> Плата" (в кавычках - имя платы в Arduino IDE):
//     - ESP32 (ESP32-WROOM-32) - "ESP32 Dev Module"
//     - ESP32-S2               - "ESP32S2 Dev Module"
//     - ESP32-S2 mini          - "LOLIN S2 Mini"
//     - ESP32-S3               - "ESP32S3 Dev Module"
//     - ESP32-S3 mini          - "LOLIN S3 Mini" / "LOLIN S3 Mini Pro"
//     - ESP32-C3               - "ESP32C3 Dev Module"
//     - ESP32-C3 mini          - "LOLIN C3 Mini"
//     - ESP32-C3 SuperMini     - "Nologo ESP32C3 Super Mini" / MakerGO ESP32 C3 SuperMini"
//
//   Разметка разделов памяти - меню "Инструменты -> Flash Size" и "Инструменты -> Partition Scheme"
//   В меню "Flash Size" укажите размер флэш-памяти вашей платы (4MB / 8MB / 16MB / 32MB).
//   Указанный размер должен соответствовать реальному имеющемуся на вашей плате размеру памяти
//
//   Требования к разметке разделов памяти микроконтроллера:
//     - раздел приложения не менее 2 МБ,
//     - файловая система обязательна, размер не менее 1.5 МБ, можно больше.
//       Обязательно тип SPIFFS, в противном случае веб-интерфейс работать не будет.
//     - Раздел OTA может отсутствовать совсем, или, если есть - должен быть по размеру таким же как
//       выбранный размер раздела приложения
//
// -------------------------------------------------------------------------------------------------------
//
// Настройки ArduinoIDE
//   для Wemos, NodeMCU и ESP32 смотри на скриншотах в корневой папке проекта - setitngs-wemos.png, setitngs-nodemcu.png и setitngs-esp32.png
//
//   Внимание!!!
//     Настройки сборки в меню "Инструменты" для Wemos приведены на указанном скриншоте испробованы и в большинстве случаев работают нормально.
//     Однако мне встречались экземпляры, которые при данной настройке даже не запускались - в мониторе порта при старте контроллера только немного мусора.
//     Для таких плат выберите значение "Flash Mode: DIO". Если не запустится и с ним - выбирайте значение "Flash Mode: DOUT (compatible)"
//     Если и дальше будут проблемы - пробуйте вариант "Flash frequency" понижать с 80 MHz до 40 MHz
//     Вероятно с какими-то комбинациями этих настроек контроллер запустится
//
//     Второй момент: большинство микроконтроллеров ESP8266 нормально работают при установки частоты CPU в 160MHz.
//     Если на частоте 160MHz не запускается - попробуйте снизить частоту CPU в меню "Интсрументы", "CPU Frequency" до стандартных 80MHz
//
//     Третий момент: Прошивка достигла предела, при котором при всех включенных возможностях скетч на ESP32 с 4МБ флэш-памяти
//     не умещается в раздел приложения разметок с OTA (1.25 МБ).
//     Если при компиляции выдается ошибка - размер скетча превысил размер слота приложения - вам придется
//     - либо отказаться от обновления "по воздуху":
//         1. Установите в настройках скетча USE_OTA = 0
//         2. В меню "Инструменты", "Partition Scheme" - выберите "No OTA (2MB APP/2MB SPIFFS)" (раздел приложения 2 МБ, файловая система 1.875 МБ)
//     - либо выбирать плату с бОльшим размером флэш-памяти - 8MB или 16MB с соответствующей разметкой разделов, у которой
//       раздел приложения не менее 3 МБ, а файловая система не менее 1.5 МБ - например для 8 МБ: "8M with spiffs (3MB APP/1.5MB SPIFFS)"
//       (два слота приложения по 3.19 МБ - обновление по воздуху сохраняется)
//
// -------------------------------------------------------------------------------------------------------
//
// *** Настройка параметров прошивки под вашу конфигурацию оборудования
//
// Для начала работы выполните настройки параметров прошивки - укажите нужные значения в файлах
//  a_def_hard.h - подключает файлы параметров, задает размеры буферов очередей команд
//  a_def_devc.h - параметры вашей платы и матрицы, наличие дополнительных модулей, пины подключения, использование возможностей прошивки,
//                 имя устройства в сети, язык интерфейса, часовой пояс, коды регионов погоды и т.д.
//  a_def_pass.h - параметры подключения к сети - имя сети, пароль, ключи API для получения погоды и т.д.
//  a_def_soft.h - параметры эффектов и значения по умолчанию для параметров, не заданных в других файлах
//
// Внимание! Файлов a_def_devc.h и a_def_pass.h в комплекте репозитория нет - они содержат личные настройки и в репозиторий не входят.
// Перед первой сборкой и настройкой проекта извлеките их из архива public.zip, находящегося в папке скетча,
// и отредактируйте под свое устройство.
//
// Большинство параметров в последствии могут быть изменены в Web-интерфейсе при подключении к устройству или в приложении на смартфоне,
// если таковое уже есть для текущей версии прошивки.
//
// -------------------------------------------------------------------------------------------------------
//
// *** FastLED
//
// Прошивка собрана и проверена с библиотекой FastLED версии 3.10.10 (ядра ESP32 v2.0.17 / v4.0.0 и ESP8266 v3.1.2).
// С более ранними версиями библиотеки FastLED прошивка собираться не будет.
//
// -------------------------------------------------------------------------------------------------------
//
// *** ArduinoJSON
//
// Получение сведений о погоде с серверов погоды используют JSON формат сообщения.
// По заявлению разработчика библиотеки ArduinoJSON версии 6.x оптимизированы для минимизации использования памяти,
// в то время как более новые версии 7.х имеют расширенный функционал и ориентированы на удобство использования
// в ущерб размеру используемой памяти. Код проекта совместим с обеими версиями библиотеки (адаптируется автоматически
// директивами условной компиляции по макросу ARDUINOJSON_VERSION_MAJOR - см. a_def_soft.h и weather.ino),
// Проверено сборкой с ArduinoJSON версий 6.21.5 и 7.4.3
// ArduinoJSON версии 6.21.5 - есть в папке libraries проекта.
//
// -------------------------------------------------------------------------------------------------------
//
// *** MP3 DFPlayer
//
// Используйте версию библиотеки DFPlayer_Mini_Mp3_by_Makuna из папки libraries проекта - это версия 1.1.1
// Более новые версии этой библиотеки из предлагаемых в Library Manager of Arduino IDE (например, 1.2.0) - в отличии от 1.1.1
// почему-то не находят файлов звуков на SD-карте - скетч при запуске скажет, что MP3 плеер недоступен.
//
// Будет ли работать MP3 DFPlayer - чистая лотерея, зависит от чипа и фаз луны
// В некоторых случаях может быть циклическая перезагрузка после подключения к сети,
// в некоторых случаях - перезагрузка микроконтроллера при попытке проиграть мелодию будильника из приложения
// Но, может и работать нормально.
//
// Вероятнее всего нестабильность работы плеера зависит от версии библиотеки SoftwareSerial, входящей в состав ядра.
// Используйте только рекомендованные выше проверенные версии ядра и библиотек
//
// Некоторые пользователи сообщали, что плеер напрочь отказывался работать при использовании пинов D3 и D4, которые по умолчанию назначены в скетче.
// При этом на D3 с любым другим пином или D4 с любым другим пином - проблем не возникало. Если на D3,D4 не заработало -
// попробуйте использовать другую коммбинацию пинов.
//
// Другая вероятная причина возможных сбоев плеера - (не)стабильность или недостаточное (или завышенное)
// напряжение питание платы плеера или недостаток тока, предоставляемого БП для питания плеера.
// По Datasheet напряжение питания DFPlayer - 4.2 вольта (с допустимым заявленным диапазоном 3.3В..5В), однако при использовании напряжения
// 5 вольт или чуть выше - плеер работает нестабильно (зависит от чипа - как повезет).
//
// Общая рекомендация - питать всю систему от напряжения 4.9 вольта при необходимости используя подпирающий кремниевый диод между
// GND блока питания (матрицы) - катод диода и пином GND микроконтроллера / DFPlayer`a =- анод диода.
//
// -------------------------------------------------------------------------------------------------------
//
// *** Дополнительный индикатор TM1637
//
// Библиотеку TM1637 следует обязательно устанавливать из папки проекта. В ней сделаны исправления, позволяющие
// компилироваться проекту для микроконтроллера ESP32. Со стандартной версией библиотеки из менеджера библиотек
// проект не будет компилироваться.
//
// -------------------------------------------------------------------------------------------------------
//
// *** Синхронизация устройств по протоколу E1.31
//
// Библиотеку ESPAsyncE131 следует обязательно устанавливать из папки проекта. В ней исправлены ошибки стандартной
// библиотеки (добавлен деструктор и освобождение выделяемых ресурсов), а также добавлен ряд функций, позволяющих
// осуществлять передачу сформированных пакетов в сеть. Со стандартной версией библиотеки из менеджера библиотек
// проект не будет компилироваться. Вещание ведется в Multicast UDP в локальной сети.
// В настройках роутера Multicast должен быть разрешен, роутер и сеть обладать достаточной пропускной способностью.
//
// При недостаточной пропускной способности роутера вывод трансляции может проходить неравномерно, с рывками.
// Некоторые роутеры (например TPLink Archer C80) имеют кривую реализацию протокола маршрутизации multicast
// трафика, отдают полученные пакеты в сеть неравномерно. При большом входящем трафике роутер может "зависать", тогда
// компьютеры в локальной сети будут писать "нет подключения к интернет". Так же на этом роутере наблюдалось полное зависание сети,
// от 1 до 10 минут или до перезагрузки роутера при внезапном отключении одного из приемников multicat трафика.
//
// --------------------------------------------------------
//
// *** Web-интерфейс
//
// Web-интерфейс использует библиотеку ESP Async WebServer версии 3.12.1 (устанавливается из Менеджера библиотек Arduino IDE) -
// для ESP32 совместно с библиотекой Async TCP 3.6.1, для ESP8266 - с библиотекой ESP Async TCP 2.0.0.
//
//
// У владельцев iPhone могут наблюдаться следующие проблемы:
// вместо открытия запрошенной странички предлагается сохранить файл index.html.gz на диск.
// Для исправления такого поведения нужно сделать правки в исходном коде:
//
// C:\Users\<user>\Documents\Arduino\libraries\ESP_Async_WebServer\src\WebResponses.cpp -- найдите фрагмент кода,
// который добавляет заголовок Content-Disposition и закомментируйте его, как показано ниже:
//
// if (download) {
//    // Extract filename from path and set as download attachment
//    int filenameStart = path.lastIndexOf('/') + 1;
//    const char *filename = path.c_str() + filenameStart;
//    String buf;
//    buf.reserve(sizeof(T_attachment) - 1 + strlen(filename) + 2);
//    buf = T_attachment;
//    buf += filename;
//    buf += "\"";
//    // addHeader(T_Content_Disposition, buf, false); // <== закомментируйте эту строку
//  } else {
//    // Serve file inline (display in browser)
//    addHeader(T_Content_Disposition, T_inline, false);
//  }
//
// Прошивка требует компиляции с выделением места под файловую систему LittleFS, в которой хранятся в файлах некоторые настроки,
// файлы резервного копирования, файл карты индексов адресации светодиодов матрицы, файлы Web-интерфейса, а также файлы картинок,
// нарисованные пользователем в режиме рисования и используемые в эффекте "Слайды"
//
// Для выделения места под файловую систему в меню "Инструменты" Arduino IDE в настройке распределения памяти устройства выберите вариант:
//   Для микроконтроллеров ESP8266 с 4МБ флэш-памяти рекомендуется вариант "Flash Size: 4MB(FS:2MB OTA:~1019KB)"
//   Для микроконтроллеров ESP32   с 4МБ флэш-памяти рекомендуется вариант "Partition scheme: "No OTA 2MB APP/2MB SPIFFS";
// Также см. выше рекомендации по выбору разметки разделов мпамяти микроконтроллера.
//
// После того, как прошивка будет загружена в микроконтроллер - не забудьте загрузить файлы из подпапки data в файловую систему микроконтроллера
// https://github.com/vvip-68/LedPanelWiFi/wiki/Загрузка-данных-в-файловую-систему-МК
//
// Плагины к IDE 1.8.19 и 2.x.x находятся в папке проекта tools/LittleFS_Uploader - читай файл readme в папке - инструкция по установке и использованию
//
// --------------------------------------------------------
//
// *** SD-карта
//
// Некоторые SD-shield требуют напряжения питания 5 вольт, некоторые - 3.3 вольта
// Если на SD-shield подать напряжение, не соответствующее его характеристикам - файлы с SD карты также будут не видны.
// При использовании "матрешки" из Wemos d1 mini (ESP8266) и соотвествующего ей Shield SD-card (плата SD-card ставится этажеркой на плату микроконтроллра)
// обязательно подтягивать пин D8 к земле резистором 10 кОм
//
// Рекомендуемый к использованию шилд SD-карты: https://aliexpress.ru/item/32718621622.html
// Он удобно устанавливается "матрешкой" на платы микроконтроллеров
//   ESP8266 - Wemos d1 mini       - https://aliexpress.ru/item/32630518881.html
//   ESP32   - Wemos d1 mini esp32 - https://aliexpress.ru/item/1005006371447527.html
//
// --------------------------------------------------------
//
// *** OTA - обновление "по воздуху" - Over The Air - без подключения к USB
//
// Обычно для обновления по воздуху, требуется, чтобы разметка флэш-памяти содержала два слота приложения (ota_0 / ota_1) -
// тогда новая прошивка пишется в свободный слот, а прежняя остается до успешной проверки новой:
//   Для микроконтроллеров ESP8266 с 4МБ флэш-памяти - вариант "Flash Size: 4MB(FS:2MB OTA:~1019KB)"
//   (два слота приложения по ~1019 КБ, прошивка ESP8266 ~0.75 МБ, файловая система 2 МБ) - OTA работает
//   Для микроконтроллеров ESP32 с 4МБ флэш-памяти OTA не работает: прошивка микроконтроллера занимает
//   1.81 ... 1.95 МБ, а слот приложения в разметке с OTA "Default 4MB with spiffs
//   (1.2MB APP/1.5MB SPIFFS)" всего 1.25 МБ - прошивка в него не помещается.
//
// Если прошивка не помещается в раздел приложения - компилятор Arduino IDE выдает ошибку и прошивка не собирается
// (размер скетча превышает доступное место - например 138% для прошивки 1.81 МБ в слот 1.25 МБ).
// В таком случае нужно пойти по одному из следующих путей:
// - Взять плату с бОльшим размером установленной флэш-памяти - 8MB или 16MB и указать соответствующий размер в меню "Инструменты",
//   а в "Partition Scheme" выбрать разметку с двумя слотами приложения не менее 3 МБ и файловой системой не менее 1.5 МБ.
//   Для 8 МБ это "8M with spiffs (3MB APP/1.5MB SPIFFS)" (слоты приложения по 3.19 МБ, файловая система 1.5 МБ) - OTA сохраняется.
// - Отказаться от обновления по воздуху, выбрав в меню "Инструменты" Arduino IDE в настройке распределения памяти устройства вариант:
//     Для микроконтроллеров ESP32 с 4МБ флэш-памяти - "Partition scheme: No OTA (2MB APP/2MB SPIFFS)" (раздел приложения 2 МБ, файловая система 1.875 МБ);
//     Для микроконтроллеров ESP8266 - перейти на микроконтроллер ESP32 а также установив в настройках скетча константу USE_OTA в значение 0
//
// В файловой системе хранятся файлы веб-интерфейса, тексты бегущей строки, файлы сохраненных настроек - backup
// Необязательные файлы - файлы картинок пользователя для рисования и эффекта "Слайды", для матриц небольшого размера - могут храниться файлы эффектов SD-карты
// при эмуляции SD-карты, если она физически отсутствует.
//
// --------------------------------------------------------
//
// *** Известные проблемы -- 1
//
// Могут проявляться на версиях ядра 3.1.2 на микроконтроллерах ESP8266.
//
// На некоторых режимах сам эффект не отображается, но в начале матрицы мерцает один светодиод.
// В основном это происходит на микроконтроллерах ESP8266 и связана с реализацией библиотеки FastLED и ее взаимодействия с ядром микроконтроллера.
// И то и другое требует критических секций для вывода последовательности бит на ленту и обработку сигналов (поддержку протоколов) WiFi.
// На ESP32, имеющих два ядра FastLED работает на одном ядре, протокол WiFi - на другом и они не пересекаются - проблемы не возникает.
// На ESP8266 эти процессы могут мешать друг другу. В результате - либо мерцающий светодиод, либо проблемы подключения к сети.
// Тема известная (см. https://github.com/FastLED/FastLED/issues/1599 и другие по слову "flicker").
// Надежного решения не существует.
//
// Возможно поможет следующее:
//
//    На примере FastLED 3.10.10, впрочем к другим версиям, думаю тоже применимо:
//    Идете в папку где установлена библиотека FastLED. Примерно - C:\Users\<user>\Documents\Arduino\libraries\FastLED\src\platforms\esp\8266
//    и находите там файл clockless_esp8266.h
//
//    Где-то в первых строках этого файла находите строки
//    #ifndef FASTLED_ESP8266_CLOCKLESS_WAIT_TIME
//    #define FASTLED_ESP8266_CLOCKLESS_WAIT_TIME 85
//    #endif
//
//    Меняете вот это **85** на, скажем, 100 и пересобираете  проект.
//    Если не помогает - попробуйте последовательно увеличивать это значение 150-200-250-300-350, каждый раз пересобирая проект.
//    В 99% случаев это должно помочь.
//
// *******************************************************************************************************
// *                                              WIFI ПАНЕЛЬ                                            *
// *******************************************************************************************************

#include "a_def_hard.h"     // Определение параметров матрицы, пинов подключения и т.п
#include "a_def_soft.h"     // Определение параметров эффектов, переменных программы и т.п.
#include "timeProcessor.h"  // Класс менеджмента времени (NTP, работа с временем)

void setup() {
  #if defined(ESP8266)
    ESP.wdtEnable(WDTO_8S);
    WiFi.setSleepMode(WIFI_NONE_SLEEP);
  #endif

  // пинаем генератор случайных чисел
  #if defined(ESP8266) && defined(TRUE_RANDOM)
  uint32_t seed = (int)RANDOM_REG32;
  #else
  uint32_t seed = (int)(analogRead(0) ^ micros());
  #endif
  randomSeed(seed);
  random16_set_seed(seed);

  MAX_EFFECT = CountTokens(EFFECT_LIST, ',');

  initializeEEPROM();

  if (vDEBUG_SERIAL) {
    Serial.begin(115200);
    delay(300);
    if (!isEEPROMBeginOk) DEBUGLN(F("EEPROM: ошибка инициализации (EEPROM.begin)"));
  }

  bool isWireInitialized = getWiringInitialized();
  if (!(isWireInitialized && isEEPROMInitialized)) {
    initializeWiring();
  }
  loadWiring();

  host_name = HOST_NAME;
  host_name.replace(' ','_');

  DEBUGLN();
  DEBUGLN();
  DEBUGLN(FIRMWARE_VER);

  DEBUG(F("Контроллер: "));
  DEBUGLN(MCUTypeEx());

  {
    #if defined(ESP32) && defined(ARDUINO_ESP32_RELEASE)
      String core_type = F("ESP32");
      String core_version(ARDUINO_ESP32_RELEASE);
    #elif defined(ESP8266) && defined(ARDUINO_ESP8266_RELEASE)
      String core_type = F("ESP8266");
      String core_version(ARDUINO_ESP8266_RELEASE);
    #endif
    if (core_version.length() > 0) {
      DEBUG(F("Версия ядра: "));
      DEBUG(core_type);
      core_version.replace("_", ".");
      DEBUG(F(" v"));
      DEBUGLN(core_version);
    }
  }

  {
    String fv(FASTLED_VERSION);
    String fv_maj(fv.substring(1,4).toInt());
    String fv_min(fv.substring(4).toInt());
    DEBUG(F("FastLED: v")); DEBUG(fv[0]); DEBUG('.');  DEBUG(fv_maj); DEBUG('.'); DEBUG(fv_min);
    DEBUGLN();
  }

  {
    DEBUG(F("ArduinoJSON: v")); DEBUG(ARDUINOJSON_VERSION);
    DEBUGLN();
  }

  #if defined(ASYNCWEBSERVER_VERSION)
  {
    // ESPAsyncWebServer v2.10.0+ (ESP32Async): src/ESPAsyncWebServer.h, с v3.12.x - src/AsyncWebServerVersion.h
    DEBUG(F("ESPAsyncWebServer: v")); DEBUG(ASYNCWEBSERVER_VERSION);
    DEBUGLN();
  }
  #endif

  if (!isEEPROMInitialized) {
    // Сама инициализация выполняется выше по коду. Тут - просто вывод сообщения о событии, когда уже разрешен вывод в Serial
    DEBUGLN();
    DEBUGLN(F("Инициализация EEPROM..."));
  }

  DEBUG(F("Версия EEPROM: 0x"));
  DEBUGLN(IntToHex(eeprom_id, 2));
  if (eeprom_id != EEPROM_OK) {
    DEBUG(F("Обновлено до: 0x"));
    DEBUGLN(IntToHex(EEPROM_OK, 2));
  }

  DEBUGLN();

  {
    String system_name(getSystemName());
    if (system_name.length() == 0) {
      system_name = host_name;
      system_name.replace('_',' ');
    }

    DEBUG(F("Host: '"));
    DEBUG(host_name);
    DEBUG(F("\'\nИмя : '"));
    DEBUG(system_name);
    DEBUGLN(F("\'\nИнициализация файловой системы... "));
  }

  spiffs_ok = LittleFS.begin();
  if (!spiffs_ok) {
    DEBUGLN(F("Ошибка монтирования LittleFS!"));
  }

  PGM_P sUsed  = PSTR("Использовано ");
  PGM_P sFrom  = PSTR(" из ");
  PGM_P sByte  = PSTR(" байт");

  #if defined(ESP8266)
  PGM_P sError = PSTR("Ошибка получения сведений о файловой системе.");
  #endif

  if (spiffs_ok) {
    // AI: удалить временные файлы загрузки (*.part), оставшиеся после перезагрузки или обрыва питания
    uint16_t uploadParts = cleanupUploadPartFiles();
    if (uploadParts) { DEBUG(F("Удалено временных файлов загрузки: ")); DEBUGLN(uploadParts); }
    #if defined(ESP32)
      spiffs_total_bytes = LittleFS.totalBytes();
      spiffs_used_bytes  = LittleFS.usedBytes();
      DEBUG(sUsed); DEBUG(spiffs_used_bytes); DEBUG(F(sFrom)); DEBUG(spiffs_total_bytes); DEBUGLN(sByte);
    #else
      FSInfo fs_info;
      if (LittleFS.info(fs_info)) {
        spiffs_total_bytes = fs_info.totalBytes;
        spiffs_used_bytes  = fs_info.usedBytes;
        DEBUG(sUsed); DEBUG(spiffs_used_bytes); DEBUG(sFrom); DEBUG(spiffs_total_bytes); DEBUGLN(sByte);
      } else {
        DEBUGLN(sError);
    }
    #endif
  } else {
    DEBUGLN(F("Файловая система недоступна."));
    DEBUGLN(F("Управление через Web-канал недоступно."));
    DEBUGLN(F("Функционал \"Бегущая строка\" недоступен."));
  }

  #if defined(ESP8266)
  ESP.wdtFeed();
  #else
  delay(1);
  #endif
  loadSettings();

  // Карта индексов адресации диодов загружается до allocateLeds(): если включена адресация
  // "карта индексов" (sMATRIX_TYPE == 2), но файл карты отсутствует или не читается, тип адресации
  // сбрасывается на "зигзаг" (0) и размеры матрицы пересчитываются здесь же - иначе leds[] и линии
  // вывода остались бы от геометрии карты индексов (mapWIDTH x mapHEIGHT), а номера диодов считались
  // бы уже по зигзагу (обращение к leds[] за границами массива)
  bool ok = loadIndexMap();
  if (sMATRIX_TYPE == 2 && (!ok || mapListLen == 0)) {
    DEBUGLN(F("Карта индексов не загружена - адресация переключена на \"зигзаг\""));
    sMATRIX_TYPE = 0;
    putMatrixSegmentType(sMATRIX_TYPE);
    calcMatrixSizes();
  }

  FastLED.setBrightness(deviceBrightness);
  if (CURRENT_LIMIT > 0) {
    FastLED.setMaxPowerInVoltsAndMilliamps(5, CURRENT_LIMIT);
  }

  // AI: построить кэш номеров пикселей для текущей геометрии (карта индексов загружена и sMATRIX_TYPE определён выше, до allocateLeds)
  buildPixelMap();

  // Настройки ленты
  if (!allocateLeds()) {  // leds = new CRGB[NUM_LEDS + 1];
    DEBUGLN(F("ВНИМАНИЕ: массив LEDS не выделен или линии не добавлены - вывод на матрицу невозможен"));
  }

  DEBUGLN();

  delay(10);

  FastLED.clear(true);
  FastLED.show();

  // Настройка кнопки
  #if (USE_BUTTON  == 1)
    int8_t pin_btn = getButtonPin();
    if (pin_btn >= 0) {
      if (vBUTTON_TYPE == 0)
        butt = new GButton(pin_btn, LOW_PULL, NORM_OPEN);    // Для сенсорной кнопки
      else
        butt = new GButton(pin_btn, HIGH_PULL, NORM_OPEN);   // Для обычной кнопки
    }
    if (butt != nullptr) {
      butt->setStepTimeout(100);
      butt->setClickTimeout(250);
      butt->setDebounce(50);
      butt->tick();
      butt->resetStates();
    }
  #endif

  #if defined(ESP8266)
  ESP.wdtFeed();
  #else
  delay(1);
  #endif

  // -----------------------------------------
  // Вывод основных возможностей: поддержка в прошивке -
  // включена или выключена + некоторые параметры
  // -----------------------------------------

  PGM_P sDirection = PSTR("  Направление: ");
  PGM_P sType      = PSTR("  Тип: ");
  PGM_P sLeftDown  = PSTR("левый нижний");
  PGM_P sLeftUp    = PSTR("левый верхний");
  PGM_P sRightDown = PSTR("правый нижний");
  PGM_P sRightUp   = PSTR("правый верхний");
  PGM_P sToRight   = PSTR("вправо");
  PGM_P sToLeft    = PSTR("влево");
  PGM_P sToUp      = PSTR("вверх");
  PGM_P sToDown    = PSTR("вниз");
  PGM_P sZigzag    = PSTR("зигзаг");
  PGM_P sParallel  = PSTR("параллельная");

  DEBUG(F("Матрица: "));
  if (vDEVICE_TYPE == 0) DEBUG(F("труба "));
  if (vDEVICE_TYPE == 1) DEBUG(F("плоская "));
  DEBUG(pWIDTH); DEBUG('x'); DEBUGLN(pHEIGHT);

  if (sMATRIX_TYPE == 2) {
    DEBUGLN(F("Aдресация: карта индексов"));
  } else {
    DEBUGLN(F("Адресация: по подключению"));
    DEBUG(F("  Угол: "));
    if (sCONNECTION_ANGLE == 0) { DEBUGLN(sLeftDown); } else
    if (sCONNECTION_ANGLE == 1) { DEBUGLN(sLeftUp); }   else
    if (sCONNECTION_ANGLE == 2) { DEBUGLN(sRightUp); }  else
    if (sCONNECTION_ANGLE == 3) { DEBUGLN(sRightDown); }
    DEBUG(sDirection);
    if (sSTRIP_DIRECTION == 0) { DEBUGLN(sToRight); }   else
    if (sSTRIP_DIRECTION == 1) { DEBUGLN(sToUp); }      else
    if (sSTRIP_DIRECTION == 2) { DEBUGLN(sToLeft); }    else
    if (sSTRIP_DIRECTION == 3) { DEBUGLN(sToDown); }
    DEBUG(sType);
    if (sMATRIX_TYPE == 0) { DEBUGLN(sZigzag); } else
    if (sMATRIX_TYPE == 1) { DEBUGLN(sParallel); }

    if (mWIDTH > 1 || mHEIGHT > 1) {
      DEBUG(F("  Размер сегмента: "));
      DEBUG(WIDTH); DEBUG('x'); DEBUGLN(HEIGHT);
      DEBUG(F("Cегменты: "));
      DEBUG(mWIDTH); DEBUG('x'); DEBUGLN(mHEIGHT);
      DEBUG(F("  Угол: "));
      if (mANGLE == 0) { DEBUGLN(sLeftDown); } else
      if (mANGLE == 1) { DEBUGLN(sLeftUp); } else
      if (mANGLE == 2) { DEBUGLN(sRightUp); } else
      if (mANGLE == 3) { DEBUGLN(sRightDown); }
      DEBUG(sDirection);
      if (mDIRECTION == 0) { DEBUGLN(sToRight); } else
      if (mDIRECTION == 1) { DEBUGLN(sToUp); } else
      if (mDIRECTION == 2) { DEBUGLN(sToLeft); } else
      if (mDIRECTION == 3) { DEBUGLN(sToDown); }
      DEBUG(sType);
      if (mTYPE == 0) { DEBUGLN(sZigzag); } else
      if (mTYPE == 1) { DEBUGLN(sParallel); }
    }
  }

  // ---------- Пины подключения ленты --------------

  bool hasLedOut = getLedLineUsage(1) || getLedLineUsage(2) || getLedLineUsage(3) || getLedLineUsage(4);
  if (hasLedOut) {
    DEBUGLN(F("Вывод на ленту:"));
    for (uint8_t i = 1; i <= 4; i++) {
      bool isLineUsed = getLedLineUsage(i);
      if (isLineUsed) {
        int8_t    led_pin = getLedLinePin(i);
        uint16_t  led_start = getLedLineStartIndex(i);
        uint16_t  led_count = getLedLineLength(i);
        if (led_start + led_count > NUM_LEDS) {
          led_count = NUM_LEDS - led_start;
        }
        int8_t    led_rgb = getLedLineRGB(i);
        DEBUG(F("  Линия ")); DEBUG(i); DEBUG(F(" PIN=")); DEBUG(pinName(led_pin)); DEBUG(F(", START=")); DEBUG(led_start); DEBUG(F(", COUNT=")); DEBUG(led_count); DEBUG(F(", COLORS=")); DEBUGLN(getColorOrderName(led_rgb));
      }
    }
  } else {
    DEBUGLN(F("Вывод на ленту: нет назначенных пинов вывода"));
  }

  // ------------------------------------------------

  DEBUGLN();
  DEBUGLN(F("Доступные возможности:"));

  DEBUG(F("+ Язык интерфейса: "));
  DEBUGLN(UI);

  DEBUG(F("+ Бегущая строка: шрифт "));
  if (BIG_FONT == 0)
    DEBUGLN(F("5x8"));
  if (BIG_FONT == 2)
    DEBUGLN(F("8x13"));
  if (BIG_FONT == 1)
    DEBUGLN(F("10x16"));

  #if (USE_BUTTON == 1)
    DEBUG(F("+ Кнопка управления: "));
    if (vBUTTON_TYPE == 0) DEBUG(F("сенсорная PIN="));
    if (vBUTTON_TYPE == 1) DEBUG(F("тактовая PIN="));
    DEBUGLN(pinName(getButtonPin()));
  #else
    DEBUGLN(F("- Кнопка управления"));
  #endif

  DEBUGLN(F("+ Синхронизация времени с сервером NTP"));

  DEBUG((USE_POWER == 1 ? '+' : '-'));
  DEBUG(F(" Управление питанием матрицы"));
  #if (USE_POWER == 1)
    DEBUG(F(" PIN=")); DEBUG(pinName(getPowerPin()));
    if (isTurnedOff) { DEBUGLN(F("; ВЫКЛ")); } else { DEBUGLN(F("; ВКЛ")); }
  #else
    DEBUGLN();
  #endif

  DEBUG((USE_ALARM == 1 ? '+' : '-'));
  DEBUG(F(" Управление питанием (линия будильника)"));
  #if (USE_ALARM == 1)
    DEBUG(F(" PIN=")); DEBUGLN(pinName(getAlarmPin()));
  #else
    DEBUGLN();
  #endif

  DEBUG((USE_AUX == 1 ? '+' : '-'));
  DEBUG(F(" Управление питанием (дополнительная линия)"));
  #if (USE_AUX == 1)
    DEBUG(F(" PIN=")); DEBUG(pinName(getAuxPin()));
    if (isAuxActive) { DEBUGLN(F("; ВКЛ")); } else { DEBUGLN(F("; ВЫКЛ")); }
  #else
    DEBUGLN();
  #endif

  DEBUG((USE_WEATHER == 1 ? '+' : '-'));
  DEBUGLN(F(" Получение информации о погоде"));

  if (spiffs_ok) {
    DEBUGLN(F("+ Управление через Web-канал"));
  }

  DEBUG((USE_E131 == 1 ? '+' : '-'));
  DEBUGLN(F(" Групповая синхронизация по протоколу E1.31"));

  DEBUG((USE_TM1637 == 1 ? '+' : '-'));
  DEBUG(F(" Дополнительный индикатор TM1637"));
  #if (USE_TM1637 == 1)
    DEBUG(F(" DIO=")); DEBUG(pinName(getTM1637DIOPin())); DEBUG(F(" CLK=")); DEBUGLN(pinName(getTM1637CLKPin()));
  #else
    DEBUGLN();
  #endif

  DEBUG((USE_SD == 1 ? '+' : '-'));
  DEBUG(F(" Эффекты Jinx! с SD-карты"));
  DEBUG(USE_SD == 1 && FS_AS_SD == 1 ? String(F(" (эмуляция в FS)")) : "");
  #if (USE_SD == 1 && FS_AS_SD == 0)
    // CS (chip select) может быть изменен и задается в настройках
    // CLK, MISO, MOSI - аппаратные пины, фиксированы и SD-карта может быть подключена только к ним
    DEBUG(F(" CS=")); DEBUG(pinName(SD_CS_PIN));
    #if defined(ESP8266)
      DEBUGLN(F(", CLK=D5, MISO=D6, MOSI=D7"));
    #else
      DEBUG(F(", CLK=G"));
      DEBUG(SCK);
      DEBUG(F(", MISO=G"));
      DEBUG(MISO);
      DEBUG(F(", MOSI=G"));
      DEBUGLN(MOSI);
    #endif
  #else
    DEBUGLN();
  #endif

  DEBUG((USE_MP3 == 1 ? '+' : '-'));
  DEBUG(F(" Поддержка MP3 Player"));
  #if (USE_MP3 == 1)
    DEBUG(F(" STX=")); DEBUG(pinName(getDFPlayerSTXPin())); DEBUG(F(" SRX=")); DEBUGLN(pinName(getDFPlayerSRXPin()));
  #else
    DEBUGLN();
  #endif

  DEBUG((USE_OTA == 1 ? '+' : '-'));
  DEBUGLN(F(" Поддержка OTA"));

  DEBUG((USE_TEXT_CACHE == 1 ? '+' : '-'));
  DEBUG(F(" Кэш текстов бегущей строки: "));
  if (USE_TEXT_CACHE == 1) {
    DEBUG(TEXT_CACHE_LINE_SIZE); DEBUGLN(F(" символов на строку"));
  } else {
    DEBUGLN(F(" отключен"));
  }

  #if defined(ESP8266)
  ESP.wdtFeed();
  #else
  delay(1);
  #endif
  DEBUGLN();

  // Инициализация SD-карты
  #if (USE_SD == 1)
    InitializeSD();
  #endif

  // Проверить наличие резервной копии настроек EEPROM в файловой системе MK и/или на SD-карте
  eeprom_backup = checkEepromBackup();
  if (eeprom_backup > 0) {
    // Имя файла соответствует версии EEPROM
    String fileName(F("eeprom_0x")); fileName += IntToHex(EEPROM_OK, 2); fileName += ".hex";
    // Найдено на SD?
    if ((eeprom_backup & 0x02) > 0) {
      String fullName(SD_BACK_STORAGE);
      if (!fullName.endsWith("/")) fullName += '/';
      fullName += fileName;
      DEBUG(F("Найдены сохраненные настройки: SD:/"));
      DEBUGLN(fullName);
    }
    // Найдено в FS?
    if ((eeprom_backup & 0x01) > 0) {
      String fullName(FS_BACK_STORAGE);
      if (!fullName.endsWith("/")) fullName += '/';
      fullName += fileName;
      DEBUG(F("Найдены сохраненные настройки: FS:/"));
      DEBUGLN(fullName);
    }
    DEBUGLN();
  }

  // Полные размеры матрицы по текущим настройкам адресации (с учётом отката карты индексов, см. выше)
  calcMatrixSizes();

  // Если Wiring еще не был инициализирован при старте программы - он инициализируется выше, в начале скетча
  // Но на тот момент неизвестно общее количество светодиодов в матрице - оно становится известным после выполнения loadSettings()
  // При инициализации включается активной только линия 1 и все светодиоды назначаются на нее
  if (!isWireInitialized) {
    putLedLineLength(1, NUM_LEDS);
  }

  // -----------------------------------------
  // В этом блоке можно принудительно устанавливать параметры, которые должны быть установлены при старте микроконтроллера
  // -----------------------------------------

  // -----------------------------------------

  #if defined(ESP8266)
  ESP.wdtFeed();
  #else
  delay(1);
  #endif

  #if (USE_BUTTON  == 1)
    if (butt != nullptr) butt->tick();
  #endif

  // Настраиваем снхронизацию времени
  TimeProcessor::getInstance().setcustomntp(getNtpServer().c_str());
  String tZone = getTimeZone();
  if (tZone.length() == 0) tZone = String(TZONE);
  applyTimeZone(tZone);
  // Назначаем коллбэк на событие синхронизации времени
  TimeProcessor::getInstance().attach_callback(ntpGotTimeCB);
  useNtp ? TimeProcessor::getInstance().enable() : TimeProcessor::getInstance().disable();
  DEBUGLN();

  #if (USE_POWER == 1)
    if (vPOWER_PIN >= 0) {
      pinMode(vPOWER_PIN, OUTPUT);
    }
  #endif

  #if (USE_ALARM == 1)
    if (vALARM_PIN >= 0) {
      pinMode(vALARM_PIN, OUTPUT);
    }
  #endif

  #if (USE_AUX == 1)
    if (vAUX_PIN >= 0) {
      pinMode(vAUX_PIN, OUTPUT);
    }
  #endif

  // Распечатать список активных эффектов
  printEffectUsage();

  #if (USE_ANIMATION == 1)
    #if defined(ESP8266)
    ESP.wdtFeed();
    #else
    delay(1);
    #endif
    // Поиск доступных анимаций
    initAnimations();
    // Поиск картинок, пригодных для эффекта "Слайды"
    initializePictures();
  #endif


  #if (USE_MP3 == 1)
    #if defined(ESP8266)
    ESP.wdtFeed();
    #else
    delay(1);
    #endif
    // Первый этап инициализации плеера - подключение и основные настройки
    InitializeDfPlayer1();
    {
      String message(F("MP3 плеер недоступен."));
      if (isDfPlayerOk) {
        InitializeDfPlayer2();
        if (!isDfPlayerOk) {
          DEBUGLN(message);
        }
      } else {
          DEBUGLN(message);
      }
    }
  #endif

  // Сформировать список файлов эффектов на SD-карте
  #if (USE_SD == 1)
    if (isSdCardExist) {
      #if defined(ESP8266)
      ESP.wdtFeed();
      #else
      delay(1);
      #endif
      DEBUGLN(F("Поиск файлов эффектов Jinx!.."));
      if (sd_card_ok) {
        loadDirectory();
        sd_card_ok = countFiles > 0;
        set_isSdCardReady(sd_card_ok);
      }
      if (!sd_card_ok) {
        DEBUGLN(F("Эффекты Jinx! на SD-карте не обнаружены"));
      }
    }
  #endif

  // Подготовить тексты бегущей строки
  InitializeTexts();

  // Проверить и распечатать список файлов для Web-управления
  web_ok = checkWebDirectory();

  // В процессе подготовки файлов списков размер свободного места в файловой системе мог значительно уменьшиться
  if (spiffs_ok) {
    DEBUGLN(DELIM_LINE);
    DEBUGLN(F("Файловая система: "));
    #if defined(ESP32)
      spiffs_total_bytes = LittleFS.totalBytes();
      spiffs_used_bytes  = LittleFS.usedBytes();
      DEBUG(sUsed); DEBUG(spiffs_used_bytes); DEBUG(F(sFrom)); DEBUG(spiffs_total_bytes); DEBUGLN(sByte);
    #else
      FSInfo fs_info;
      if (LittleFS.info(fs_info)) {
        spiffs_total_bytes = fs_info.totalBytes;
        spiffs_used_bytes  = fs_info.usedBytes;
        DEBUG(sUsed); DEBUG(spiffs_used_bytes); DEBUG(sFrom); DEBUG(spiffs_total_bytes); DEBUGLN(sByte);
      } else {
        DEBUGLN(sError);
    }
    #endif
    DEBUGLN(DELIM_LINE);
  }

  PGM_P sMemFree  = PSTR("Свободно памяти: ");
  DEBUG(sMemFree);
  printMemoryInfo();
  DEBUGLN(DELIM_LINE);

  // Подключение к сети
  connectToNetwork();

  // Обработчики событий web-сервера
  setupWebStaticHandler();

  server.onNotFound(handleNotFound);

  // preflight cors check
  server.on("/", HTTP_OPTIONS, [](AsyncWebServerRequest * request)
  {
      AsyncWebServerResponse* response = request->beginResponse(204);
      response->addHeader("Access-Control-Allow-Methods", "PUT,POST,GET,OPTIONS");
      response->addHeader("Access-Control-Allow-Headers", "Accept, Content-Type, FileSize");
      response->addHeader("Access-Control-Allow-Credentials", "false");
      request->send(response);
  });

  server.on("/", HTTP_POST,
    [](AsyncWebServerRequest * request)
    {
      // Вызывается после окончания загрузки - здесь отправляется ответ клиенту.
      // Код ответа задан в uploadSetResult() и передан через request->_tempObject (память освободит сама библиотека)
      UploadResult * result = (UploadResult *)request->_tempObject;
      uint16_t code = (result && result->code) ? result->code : 400;
      request->send(code, MIMETYPE_HTML, uploadMessage(code));
    },
    uploadChunk);

  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*");

  server.begin();

  if (spiffs_ok) {
    DEBUGLN(F("HTTP server started"));
  }

  #if (USE_E131 == 1)
    InitializeE131();
  #endif

  #if (USE_OTA == 1)
    ArduinoOTA.setHostname(host_name.c_str());

    // Заливка скетча по сетевому порту в ArduinoIDE 2.3.3 запрашивает пароль и пустой пароль не принимает.
    // Заливка скетча по сетевому порту в ArduinoIDE 1.8.19 пароль не обязателен - можно закомментировать. Если указан - спросит
    // Однако при наличии установленного пароля не выполняется загрузка файловой системы - пароль не спрашивает, просто говорит что ошибка аутентификации.
    // Без установленного пароля загрузка файловой системы плагинами 'ESP32 LittleFS Data Upload' / 'ESP8266 LittleFS Data Upload' загружается успешно
    // ArduinoOTA.setPassword((const char *)"12341234");

    ArduinoOTA.onStart([]() {
      String type;
      if (ArduinoOTA.getCommand() == U_FLASH)
        type = F("скетча...");
      else // U_SPIFFS
        type = F("файловой системы SPIFFS...");
      // NOTE: if updating SPIFFS this would be the place to unmount SPIFFS using SPIFFS.end()
      DEBUG(F("Начато обновление "));
      DEBUGLN(type);
    });

    ArduinoOTA.onEnd([]() {
      DEBUGLN(F("\nОбновление завершено"));
    });

    ArduinoOTA.onProgress([](uint32_t progress, uint32_t total) {
      if (vDEBUG_SERIAL) {
        Serial.printf("Progress: %u%%\r", (unsigned int)(progress / (total / 100)));
      }
    });

    ArduinoOTA.onError([](ota_error_t error) {
      DEBUG(F("Ошибка: "));
      DEBUGLN(error);
      if      (error == OTA_AUTH_ERROR)    { DEBUGLN(F("Неверное имя/пароль сети")); }
      else if (error == OTA_BEGIN_ERROR)   { DEBUGLN(F("Не удалось запустить обновление")); }
      else if (error == OTA_CONNECT_ERROR) { DEBUGLN(F("Не удалось установить соединение")); }
      else if (error == OTA_RECEIVE_ERROR) { DEBUGLN(F("Не удалось получить данные")); }
      else if (error == OTA_END_ERROR)     { DEBUGLN(F("Ошибка завершения сессии")); }
    });

    ArduinoOTA.begin();
  #endif

  // Открываем Web-сокет управления через web-интерфейс
  initWebSocket();

  // Настройка внешнего дисплея TM1637
  #if (USE_TM1637 == 1)
    int8_t clk_pin = getTM1637CLKPin();
    int8_t dio_pin = getTM1637DIOPin();
    if (clk_pin >= 0 && dio_pin >= 0) {
      display = new TM1637Display(clk_pin, dio_pin, 75);  // 75 - 75 мкс - задержка импульсов при выводе. Default - 100; если на дисплее не отображается или неверные символы - увеличивайте до 100
      lastDisplay[0] = _empty;
      lastDisplay[1] = _empty;
      lastDisplay[2] = _empty;
      lastDisplay[3] = _empty;
      lastDisplayBrightness = 7;
      lastDotState = false;
      display->setBrightness(7);
      display->point(false);
      display->displayByte(_empty, _empty, _empty, _empty);
    }
  #endif

  DEBUG(sMemFree);
  printMemoryInfo();

  #if (USE_WEATHER == 1)
  // Таймер получения погоды
  weatherTimer.setInterval(1000 * 60 * SYNC_WEATHER_PERIOD);
  #endif

  // Таймер рассвета
  dawnTimer.stopTimer();

  // Проверить соответствие позиции вывода часов размерам матрицы
  // При необходимости параметры отображения часов корректируются в соответствии с текущими аппаратными возможностями
  // Начальная позиция отображения центра часов - по центру доступной области матрицы
  checkClockOrigin();
  CLOCK_XC = pWIDTH / 2 + 1;

  // Если был задан спец.режим во время предыдущего сеанса работы матрицы - включить его
  // Номер спец-режима запоминается при его включении и сбрасывается при включении обычного режима или игры
  // Это позволяет в случае внезапной перезагрузки матрицы (например по wdt), когда был включен спец-режим (например ночные часы или выкл. лампы)
  // снова включить его, а не отображать случайный обычный после включения матрицы
  int8_t spc_mode = getCurrentSpecMode();
  int8_t ord_mode = getCurrentManualMode();

  // Код SPEC_MODE_NIGHT_OFF - команда, а не режим, поэтому в ветке восстановления режима не участвует
  if (spc_mode >= 0 && spc_mode < MAX_SPEC_EFFECT && spc_mode != SPEC_MODE_NIGHT_OFF) {
    // Восстановление спец-режима после перезагрузки: эффект и состояние автосмены "до" него берутся из EEPROM
    restoringSpecialMode = true;
    setSpecialMode(spc_mode);
    restoringSpecialMode = false;
    set_isTurnedOff(spc_mode == SPEC_MODE_BLACK_SCREEN);
    set_isNightClock(spc_mode == SPEC_MODE_NIGHT_CLOCK);
  } else {
    set_thisMode(ord_mode);
    if (thisMode < 0 || thisMode == MC_TEXT || thisMode >= SPECIAL_EFFECTS_START) {
      setRandomMode();
    } else {
      setEffect(thisMode);
    }
  }

  autoplayTimer = millis();

  setIdleTimer();
}

void loop() {

  // В случаях, когда требуется программный перезапуск контроллера - выполняется очистка вызовом FastLED.clear(true);
  // Однако, если сразу после этого вызвать ESP.restart() - FastLED не успевает отправить на матрицу сигнал очистки матрицы
  // Поэтому там вызывается очистка матрицы и устанавливается флаг необходимости перезапуска, засекается время
  // Только спустя 1000 мс - когда матрица уже должна очиститься - вызывается перезапуск микроконтроллера
  if (needRestart) {
    if (((uint32_t)(millis() - needRestartTime)) > 1000) {
      ESP.restart();
    }
    // Перед перезагрузкой - очистить матрицу
    FastLED.clear();
    FastLED.show();
    delay(100);
    return;
  }

  #if (USE_BUTTON  == 1)
    if (butt != nullptr) {
      butt->tick();
    }
  #endif

  #if (USE_OTA == 1)
    if (wifi_connected) {
      ArduinoOTA.handle();
    }
  #endif

  ws.cleanupClients();
  wsPingTick();                     // AI: контроль живости WebSocket-клиентов (ping/pong, см. web.ino)

  #if (USE_MP3 == 1)
    dfPlayer.loop();
  #endif

  process();
}

// -----------------------------------------

// AI: диапазон WiFi - только платы с поддержкой 5 ГГц (ESP32-C5, в ядре esp32 4.0.0 - WiFi.setBandMode()).
// На остальных платах диапазон не переключается (всегда 2.4 ГГц)
#if (CONFIG_SOC_WIFI_SUPPORT_5G)

// AI: действующий диапазон WiFi: из EEPROM (ячейка 16, команда $21 4 X; / Web-ключ WB), если не задан - WIFI_BAND профиля.
// Значения совпадают с wifi_band_mode_t: 1 - только 2.4 ГГц, 2 - только 5 ГГц, 3 - авто (2.4 + 5 ГГц)
uint8_t wifiBandEffective() {
  uint8_t band = getWifiBand();
  if (band == 0) band = WIFI_BAND;
  return constrain(band, 1, 3);
}

// AI: применить диапазон WiFi. Флаг started() в ядре выставляется асинхронно (события WIFI_EVENT_STA_START/AP_START),
// поэтому после WiFi.mode() ждём готовности STA или AP (до 1000 мс - как waitStatusBits() в WiFiSTA::begin()) -
// иначе setBandMode() пишет "You need to start WiFi first".
// Смена диапазона перезапускает WiFi (текущее подключение к сети может прерваться).
void applyWifiBand(uint8_t band) {
  band = constrain(band, 1, 3);
  uint32_t t0 = millis();
  while (!WiFi.STA.started() && !WiFi.AP.started() && millis() - t0 < 1000) {
    delay(1);
  }
  if (!WiFi.STA.started() && !WiFi.AP.started()) {
    DEBUGLN(F("WiFi не запущен - диапазон не применён"));
    return;
  }
  DEBUG(F("Диапазон WiFi: "));
  if (WiFi.setBandMode((wifi_band_mode_t)band)) {
    if (band == WIFI_BAND_MODE_2G_ONLY) DEBUGLN(F("только 2.4 ГГц"));
    else if (band == WIFI_BAND_MODE_5G_ONLY) DEBUGLN(F("только 5 ГГц"));
    else DEBUGLN(F("авто (2.4 + 5 ГГц)"));
  } else {
    DEBUGLN(F("ошибка установки"));
  }
}

#else

uint8_t wifiBandEffective() {
  return 1;    // AI: 2.4 ГГц - плата без поддержки 5 ГГц
}

void applyWifiBand(uint8_t band) {
  (void)band;  // AI: на платах без 5 ГГц диапазон не переключается
}

#endif

void startWiFi(uint32_t waitTime) {

  WiFi.disconnect(true);
  set_wifi_connected(false);

  delay(10);               // Иначе получаем Core 1 panic'ed (Cache disabled but cached memory region accessed)
  // Сначала режим, затем hostname: в ESP32 setHostname до инициализации сетевого интерфейса (WiFi.mode) не применяется
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(host_name.c_str());
  // Переключение в режим WIFI_STA закрывает точку доступа - сбросить флаг её состояния
  ap_connected = false;

  // AI: диапазон WiFi (только ESP32-C5) - из EEPROM/профиля, до WiFi.begin()
  applyWifiBand(wifiBandEffective());

  // Пытаемся соединиться с роутером в сети
  String ssid(getSsid());
  String pass(getPass());
  bool   useDHCP = getUseDHCP();

  if (ssid.length() > 0 && pass.length() > 0) {
    DEBUG(F("\nПодключение к "));
    DEBUG(ssid);

    if (!useDHCP && (IP_STA[0] + IP_STA[1] + IP_STA[2] + IP_STA[3] > 0)) {
      // Маска подсети по классу адреса (A: 255.0.0.0 - 10.x.x.x, B: 255.255.0.0 - 172.16..31.x.x, C: 255.255.255.0 - 192.168.x.x):
      // статический IP задается только в локальных сетях (см. команду $21 1), жёсткая маска /24 ломала сети класса A и B
      IPAddress mask = (IP_STA[0] < 128) ? IPAddress(255, 0, 0, 0)
                     : (IP_STA[0] < 192) ? IPAddress(255, 255, 0, 0)
                                         : IPAddress(255, 255, 255, 0);
      WiFi.config(IPAddress(IP_STA[0], IP_STA[1], IP_STA[2], IP_STA[3]),  // 192.168.0.106
                  IPAddress(IP_STA[0], IP_STA[1], IP_STA[2], GTW),        // 192.168.0.1
                  mask,                                                   // Mask (по классу адреса)
                  IPAddress(IP_STA[0], IP_STA[1], IP_STA[2], GTW),        // DNS1 192.168.0.1
                  IPAddress(8, 8, 8, 8));                                 // DNS2 8.8.8.8
      DEBUG(F(" -> "));
      DEBUG(IP_STA[0]);
      DEBUG('.');
      DEBUG(IP_STA[1]);
      DEBUG('.');
      DEBUG(IP_STA[2]);
      DEBUG('.');
      DEBUG(IP_STA[3]);
    } else {
      //WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE, INADDR_NONE);
      DEBUG(F(" -> DCHP "));
    }

    #if (USE_BUTTON == 1)
      DEBUGLN(F("\nНажмите на кнопку для прерывания подключения\nи переход в режим точки доступа"));
    #else
      DEBUGLN(F("\nЕсли подключение не будет установлено в течение 3 минут -\nбудет создана точка доступа"));
    #endif

    FastLED.clear();
    int8_t width = constrain(pWIDTH / 3, 4, 9);
    int8_t offset_x = (pWIDTH - width) / 2;
    int8_t y = pHEIGHT / 2;
    int8_t cnt2 = 0, dir = 1;

    WiFi.begin(ssid.c_str(), pass.c_str());

    // Проверка соединения (таймаут 180 секунд, прерывается при необходимости нажатием кнопки)
    // Такой таймаут нужен в случае, когда отключают электричество, при последующем включении устройство стартует быстрее
    // чем роутер успеет загрузиться и создать сеть. При коротком таймауте устройство не найдет сеть и создаст точку доступа,
    // не сможет получить время, погоду и т.д.
    bool     stop_waiting = false;
    uint32_t start_wifi_check = millis();
    uint32_t last_wifi_check = 0;
    int16_t  cnt = 0;
    uint8_t  cnt1 = 0;

    while (!(stop_waiting || wifi_connected)) {
      yield();

      #if (USE_BUTTON  == 1)
        if (butt != nullptr) butt->tick();
      #endif

      if (millis() - last_wifi_check > 100) {
        last_wifi_check = millis();
        set_wifi_connected(WiFi.status() == WL_CONNECTED);
        if (wifi_connected) {
          // Подключение установлено
          DEBUGLN();
          DEBUG(F("WiFi подключен. IP адрес: "));
          DEBUG(WiFi.localIP());
          DEBUG(F(", MAC: "));
          DEBUG(WiFi.macAddress());
          DEBUG(F(", hostname: "));
          DEBUG(WiFi.getHostname());
          DEBUG(F(", канал: "));
          DEBUG(WiFi.channel());
          #if (CONFIG_SOC_WIFI_SUPPORT_5G)
            DEBUG(F(", диапазон: "));
            DEBUGLN(WiFi.getBand() == WIFI_BAND_5G ? F("5 ГГц") : F("2.4 ГГц"));
          #else
            DEBUGLN();
          #endif
          startMDNS();
          break;
        }

        if (cnt1++ > 3) {
          cnt1 = 0; cnt++;
          if (cnt > 0 && (cnt % 50 == 0)) {
            DEBUGLN();
          }
          DEBUG('.');
        }

        if (leds != nullptr) fadeToBlackBy(leds, NUM_LEDS, 35);
        drawPixelXY(offset_x + cnt2, y, CRGB::Green);
        if (dir > 0) {
          if (cnt2++ >= width) dir = -1;
        } else {
          if (cnt2-- < 0) dir = 1;
        }
        FastLED.show();
      }

      if (millis() - start_wifi_check > waitTime) {
        // Время ожидания подключения к сети вышло
        break;
      }

      // Опрос состояния кнопки
      #if (USE_BUTTON  == 1)
        yield();
        if (butt != nullptr && butt->hasClicks()) {
          if (butt->hasClicks()) {
            DEBUGLN();
            DEBUGLN(F("\nНажата кнопка. Ожидание подключения к сети WiFi прервано."));
            stop_waiting = true;
            break;
          }
        }
      #endif

      #if defined(ESP8266)
      ESP.wdtFeed();
      #else
      delay(1);
      #endif
    }
    DEBUGLN();

    if (!wifi_connected && !stop_waiting) {
      DEBUGLN(F("Не удалось подключиться к сети WiFi."));
    }
  }
}

// mDNS: в ядре esp32 4.0.0 (espressif__mdns) при появлении или удалении AP-интерфейса работающего mDNS
// происходит паника (mdns_priv_if_init -> join_group -> esp_netif_is_netif_up с NULL - Load access fault).
// Поэтому перед сменой режима WiFi (точка доступа) mDNS останавливается и запускается заново.
void stopMDNS() {
  if (wifi_connected) mdns.end();    // mdns.begin() вызывается только при подключении к сети (startWiFi)
}

void startMDNS() {
  if (!wifi_connected) return;       // mDNS нужен только при подключении к сети WiFi
  if (ap_connected) return;          // с активной точкой доступа mDNS не запускается (паника espressif__mdns)
  if (mdns.begin(host_name)) {
    DEBUGLN(F("MDNS - запущен"));
  } else {
    DEBUGLN(F("MDNS - ошибка запуска"));
  }
}

void startSoftAP() {
  // Режим должен допускать точку доступа: в режиме только STA (WiFi.mode(WIFI_STA)) вызов
  // softAPdisconnect()/softAP() в ядре esp32 4.0.0 паникует (Guru Meditation Error: Load access fault).
  // Если к сети подключены - AP+STA (STA продолжает работать), иначе - только AP
  stopMDNS();
  WiFi.mode(wifi_connected ? WIFI_AP_STA : WIFI_AP);

  // AI: диапазон и канал точки доступа (ESP32-C5, платы с 5 ГГц):
  //   - есть подключение к сети - STA+AP в одном диапазоне: диапазон не меняем, AP в диапазоне STA (канал - канал STA);
  //   - подключения нет (в т.ч. не удалось подключиться в 5 ГГц) - точка доступа всегда в 2.4 ГГц (fallback), канал 1.
  // Диапазон применяется до softAPdisconnect()/softAP(): AP_START после WiFi.mode() уже пришёл (applyWifiBand ждёт его),
  // а канал точки доступа передаётся в softAP() явно - без канала ядро берёт 1, т.е. только 2.4 ГГц.
  // На платах без 5 ГГц - канал 1 (как было).
  uint8_t apChannel = 1;
  #if (CONFIG_SOC_WIFI_SUPPORT_5G)
    if (wifi_connected) {
      int32_t ch = WiFi.channel();
      if (ch > 0) apChannel = (uint8_t)ch;
      // Режим "только 5 ГГц": канал меньше 36 недопустим в 5 ГГц - иначе softAP() не поднимется
      if (WiFi.getBandMode() == WIFI_BAND_MODE_5G_ONLY && apChannel < 36) apChannel = 36;
      DEBUG(F("Точка доступа в диапазоне STA, канал "));
      DEBUGLN(apChannel);
    } else {
      applyWifiBand(WIFI_BAND_MODE_2G_ONLY);   // Fallback: сеть недоступна - AP в диапазоне 2.4 ГГц
      apChannel = 1;
      DEBUGLN(F("Точка доступа в диапазоне 2.4 ГГц (нет подключения к сети)"));
    }
  #endif

  WiFi.softAPdisconnect(true);
  ap_connected = false;

  String apName(getSoftAPName());
  String apPass(getSoftAPPass());

  DEBUG(F("Создание точки доступа "));
  DEBUGLN(apName);

  // IP адрес который назначается точке доступа
  IPAddress ip(192, 168, 4, 1);
  IPAddress gateway(192, 168, 4, 1);
  IPAddress subnet(255, 255, 255, 0);

  ap_connected = WiFi.softAP(apName.c_str(), apPass.c_str(), apChannel);

  // При неудаче - повторить попытку, предварительно сбросив AP. Раньше было 10 попыток с delay(500)
  // и WiFi.enableAP(false) - при отказе устройства блокировалось на ~5 секунд
  for (uint8_t j = 0; j < 3 && !ap_connected; j++) {
    yield();
    WiFi.softAPdisconnect(true);
    delay(100);

    #if defined(ESP8266)
    ESP.wdtFeed();
    #else
    delay(1);
    #endif

    DEBUG('.');
    ap_connected = WiFi.softAP(apName.c_str(), apPass.c_str(), apChannel);
  }
  DEBUGLN();

  if (ap_connected) {
    DEBUG(F("Точка доступа создана. Сеть: '"));
    DEBUG(apName);
    // Если пароль совпадает с паролем по умолчанию - печатать для информации,
    // если был изменен пользователем - не печатать
    if (strcmp(apPass.c_str(), "12341234") == 0) {
      DEBUG(F("'. Пароль: '"));
      DEBUG(apPass);
    }
    DEBUGLN(F("'."));
    DEBUG(F("IP адрес: "));
    DEBUGLN(WiFi.softAPIP());
  } else {
    DEBUGLN(F("Не удалось создать WiFi точку доступа."));
  }
  startMDNS();   // при активной точке доступа mDNS не запускается (см. startMDNS)
}

// Решение по итогам попытки подключения к сети (startWiFi): если подключения нет - создать точку доступа;
// если подключение есть и включена настройка использования точки доступа - поднять её заново
// (startWiFi переводит WiFi в режим WIFI_STA, что закрывает ранее созданную точку доступа)
void ensureApAfterWiFi() {
  if (!wifi_connected) {
    DEBUGLN(F("Не удалось подключиться к сети WiFi - создать точку доступа."));
  }
  // Точка доступа нужна при отказе подключения к сети (как fallback) или по настройке useSoftAP
  if (!wifi_connected || useSoftAP) {
    startSoftAP();
  }
}

void connectToNetwork() {
  // Подключиться к WiFi сети, ожидать подключения 180 сек пока, например, после отключения электричества роутер загрузится и поднимет сеть
  startWiFi(180000);

  // Однократное решение по режиму: точка доступа создаётся в ensureApAfterWiFi() (без двойного вызова startSoftAP)
  ensureApAfterWiFi();
}


/**
 * @brief NTP time adjustment callback
 * функция вызывается при синхронизации системного времени по NTP
 *
 */
void ntpGotTimeCB(){

  // Флаг - время получено; Если время фактически получено, но отключено использование времени - считать что и не получали
  init_time = useNtp;

  // Пересчитать / скорректировать время срабатывания будильников
  calculateDawnTime();

  // Пересчетать очередь ближайших событий {P} в бегущей строке - выставить флаг о необходимости пересчета
  needRescanText = true;
}
