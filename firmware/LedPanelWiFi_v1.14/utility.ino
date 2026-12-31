// служебные функции

// шрифт 5х7
const uint8_t font5x7[][5] PROGMEM = {
  // Вариант 1.
//{0x3e, 0x51, 0x49, 0x45, 0x3e}, // 0 0x30 48 - 0 перечеркнутый
  {0x3E, 0x41, 0x41, 0x41, 0x3E}, // 0 0x30 48 - 0 круглый
  {0x00, 0x42, 0x7f, 0x40, 0x00}, // 1 0x31 49
  {0x42, 0x61, 0x51, 0x49, 0x46}, // 2 0x32 50
  {0x21, 0x41, 0x45, 0x4b, 0x31}, // 3 0x33 51
  {0x18, 0x14, 0x12, 0x7f, 0x10}, // 4 0x34 52
  {0x27, 0x45, 0x45, 0x45, 0x39}, // 5 0x35 53
  {0x3c, 0x4a, 0x49, 0x49, 0x30}, // 6 0x36 54
  {0x01, 0x71, 0x09, 0x05, 0x03}, // 7 0x37 55
  {0x36, 0x49, 0x49, 0x49, 0x36}, // 8 0x38 56
  {0x06, 0x49, 0x49, 0x29, 0x1e}, // 9 0x39 57
  // Вариант 2                                  //  В папке проекта tools есть утилита FontMaker.
//{0x3E, 0x41, 0x41, 0x41, 0x3E}, // 0 0x30 48  //  С её помошью можно отредактировать начертания цифр по вашему вкусу.
//{0x00, 0x42, 0x7f, 0x40, 0x00}, // 1 0x31 49
//{0x42, 0x61, 0x51, 0x49, 0x46}, // 2 0x32 50
//{0x21, 0x41, 0x49, 0x4d, 0x37}, // 3 0x33 51
//{0x0F, 0x10, 0x10, 0x7F, 0x10}, // 4 0x34 52
//{0x47, 0x49, 0x49, 0x49, 0x31}, // 5 0x35 53
//{0x3e, 0x41, 0x49, 0x49, 0x30}, // 6 0x36 54
//{0x01, 0x71, 0x09, 0x05, 0x03}, // 7 0x37 55
//{0x36, 0x49, 0x49, 0x49, 0x36}, // 8 0x38 56
//{0x06, 0x49, 0x49, 0x41, 0x3E}, // 9 0x39 57
};

// шрифт 3х5 квадратный
const uint8_t font3x5[][3] PROGMEM = {
//{0b11111, 0b10001, 0b11111},    // 0
//{0b00000, 0b11111, 0b00000},    // 1
//{0b10111, 0b10101, 0b11101},    // 2
//{0b10101, 0b10101, 0b11111},    // 3
//{0b11100, 0b00100, 0b11111},    // 4
//{0b11101, 0b10101, 0b10111},    // 5
//{0b11111, 0b10101, 0b10111},    // 6
//{0b10000, 0b10000, 0b11111},    // 7
//{0b11111, 0b10101, 0b11111},    // 8
//{0b11101, 0b10101, 0b11111},    // 9
  {0x1F, 0x11, 0x1F},             // 0
  {0x00, 0x1F, 0x00},             // 1
  {0x17, 0x15, 0x1D},             // 2
  {0x11, 0x15, 0x1F},             // 3
  {0x1C, 0x04, 0x1F},             // 4
  {0x1D, 0x15, 0x17},             // 5
  {0x1F, 0x15, 0x17},             // 6
  {0x10, 0x10, 0x1F},             // 7
  {0x1F, 0x15, 0x1F},             // 8
  {0x1D, 0x15, 0x1F},             // 9
};

// шрифт 3х5 скруглённый
const uint8_t font3x5_s[][3] PROGMEM = {
//{0b01111, 0b10001, 0b11110},    // 0
//{0b01000, 0b11111, 0b00000},    // 1
//{0b10011, 0b10101, 0b01001},    // 2
//{0b10001, 0b10101, 0b11111},    // 3
//{0b11100, 0b00100, 0b11111},    // 4
//{0b11101, 0b10101, 0b10111},    // 5
//{0b01111, 0b10101, 0b10111},    // 6
//{0b10000, 0b10011, 0b11100},    // 7
//{0b11111, 0b10101, 0b11111},    // 8
//{0b11101, 0b10101, 0b11110},    // 9
  {0x0E, 0x11, 0x0E},             // 0
  {0x08, 0x1F, 0x00},             // 1
  {0x13, 0x15, 0x09},             // 2
  {0x11, 0x15, 0x0A},             // 3
  {0x18, 0x04, 0x1F},             // 4
  {0x1D, 0x15, 0x16},             // 5
  {0x0F, 0x15, 0x17},             // 6
  {0x10, 0x13, 0x1C},             // 7
  {0x0A, 0x15, 0x0A},             // 8  {0x0F, 0x15, 0x1E}
  {0x1D, 0x15, 0x1E},             // 9
};

// отображаем счёт для игр
void displayScore(uint16_t score) {
  uint8_t score_size = SCORE_SIZE;
  uint8_t score_width = 0, num_one = 0, X = 0, Y = 0;
  String  str(score);
  uint8_t str_len = str.length();
  char c;

  // Считаем сколько '1' в счете. '1' имеет более узкое знакоместо в шрифте - 5x7 - 3 колонки, 3х5 - 1 колонку
  for (uint8_t i=0; i<str.length(); i++) {
    if (str[i] == '1') num_one++;
  }

  if (score_size == 1) {
    // Выбран шрифт 5x7/ Вычисляем сколько нужно для отображения счета
    score_width = str_len * 5 + (str_len - 1) - num_one * 2;   // кол-во цифр 5x7 плюс пробелы между цифрами минус коррекция ширины '1'
    if (score_width > pWIDTH) score_size = 0;
    if (score_size == 1) {
      // Позиция начала вывода счета на матрицу
      X = (pWIDTH - score_width) / 2;
      Y = pHEIGHT / 2 - 4;
      for (uint8_t i=0; i<str.length(); i++) {
        c = str[i];
        drawDigit5x7((c - '0'), X, Y, GLOBAL_COLOR_2);
        if (c == '1') X += 4; else X += 6;
      }
    }
  }

  if (score_size == 0) {
    score_width = str_len * 3 + (str_len - 1) - num_one * 2;    // кол-во цифр 3x5 плюс пробелы между цифрами минус коррекция ширины '1'
    while (score_width > pWIDTH && str_len > 0) {
      // Ширина цифр счета не вмещается в матрицу - удалить левую цифру счета
      if (str[0] == '1' && num_one > 0) num_one--;              // Fix: уменьшаем счётчик узких цифр '1' при удалении левого символа
      str = str.substring(1);
      str_len = str.length();
      score_width = (str_len == 0) ? 0 : (str_len * 3 + (str_len - 1) - num_one * 2); // Fix: без заворота uint8_t при str_len == 0
    }

    // Позиция начала вывода счета на матрицу
    X = (pWIDTH - score_width) / 2;
    Y = pHEIGHT / 2 - 3;
    for (uint8_t i=0; i<str.length(); i++) {
      c = str[i];
      drawDigit3x5((c - '0'), X, Y, GLOBAL_COLOR_2);
      if (c == '1') X += 2; else X += 4;
    }
  }
}

// нарисовать цифру шрифт 3х5 квадратный
void drawDigit3x5(uint8_t digit, int8_t X, int8_t Y, CRGB color) {
  if (digit > 9) return;
  for (uint8_t x = 0; x < 3; x++) {
    uint8_t thisByte = pgm_read_byte(&(font3x5[digit][x]));
    for (uint8_t y = 0; y < 5; y++) {
      if (y + Y > pHEIGHT) continue;
      if (thisByte & (1 << y)) drawPixelXY(getClockX(x + X), y + Y, color);
    }
  }
}

// нарисовать цифру шрифт 3х5 скруглённый
void drawDigit3x5_s(uint8_t digit, int8_t X, int8_t Y, CRGB color) {
  if (digit > 9) return;
  for (uint8_t x = 0; x < 3; x++) {
    uint8_t thisByte = pgm_read_byte(&(font3x5_s[digit][x]));
    for (uint8_t y = 0; y < 5; y++) {
      if (y + Y > pHEIGHT) continue;
      if (thisByte & (1 << y)) drawPixelXY(getClockX(x + X), y + Y, color);
    }
  }
}

// нарисовать цифру шрифт 5х7
void drawDigit5x7(uint8_t digit, uint8_t X, uint8_t Y, CRGB color) {
  if (digit > 9) return;
  for (uint8_t x = 0; x < 5; x++) {
    uint8_t thisByte = pgm_read_byte(&(font5x7[digit][x]));
    for (uint8_t y = 0; y < 7; y++) {
      if (y + Y > pHEIGHT) continue;
      if (thisByte & (1 << (6 - y))) drawPixelXY(getClockX(x + X), y + Y, color);
    }
  }
}

// Заглушка чтения кнопок управления игрой
bool checkButtons() {
  if (buttons != 4) return true;
  return false;
}

void fillAll(uint32_t color) {
  if (leds == nullptr) return;
  fill_solid(leds, NUM_LEDS, color);
}

// залить все
void fillAll(CRGB color) {
  if (leds == nullptr) return;
  fill_solid(leds, NUM_LEDS, color);
}

// функция получения цвета пикселя по его номеру
uint32_t getPixColor(int16_t thisPixel) {
  if (leds == nullptr) return 0;
  if (thisPixel < 0 || thisPixel > NUM_LEDS - 1) return 0;
  return (((uint32_t)leds[thisPixel].r << 16) | ((uint32_t)leds[thisPixel].g << 8 ) | (uint32_t)leds[thisPixel].b);
}

// функция получения цвета пикселя в матрице по его координатам
uint32_t getPixColorXY(int8_t x, int8_t y) {
  return getPixColor(getPixelNumber(x, y));
}

// функция отрисовки точки по координатам X Y
void drawPixelXY(int8_t x, int8_t y, CRGB color) {
  if (leds == nullptr) return;
  if (x < 0 || x > pWIDTH - 1 || y < 0 || y > pHEIGHT - 1) return;
  int16_t thisPixel = getPixelNumber(x, y);
  if (thisPixel >= 0) leds[thisPixel] = color;
}

/*
void drawPixelXYF(float x, float y, CRGB color) {
  if (leds == nullptr) return;
  // extract the fractional parts and derive their inverses
  uint8_t xx = (x - (int)x) * 255, yy = (y - (int)y) * 255, ix = 255 - xx, iy = 255 - yy;

  // calculate the intensities for each affected pixel
  #define WU_WEIGHT(a,b) ((uint8_t) (((a)*(b)+(a)+(b))>>8))

  uint8_t wu[4] = {WU_WEIGHT(ix, iy), WU_WEIGHT(xx, iy),
                   WU_WEIGHT(ix, yy), WU_WEIGHT(xx, yy)};

  // multiply the intensities by the colour, and saturating-add them to the pixels
  for (uint8_t i = 0; i < 4; i++) {
    int16_t xn = x + (i & 1), yn = y + ((i >> 1) & 1);
    CRGB clr = getPixColorXY(xn, yn);
    clr.r = qadd8(clr.r, (color.r * wu[i]) >> 8);
    clr.g = qadd8(clr.g, (color.g * wu[i]) >> 8);
    clr.b = qadd8(clr.b, (color.b * wu[i]) >> 8);
    drawPixelXY(xn, yn, clr);
  }
}

void drawLine(int x1, int y1, int x2, int y2, CRGB color) {
  int deltaX = abs(x2 - x1);
  int deltaY = abs(y2 - y1);
  int signX = x1 < x2 ? 1 : -1;
  int signY = y1 < y2 ? 1 : -1;
  int error = deltaX - deltaY;

  drawPixelXY(x2, y2, color);
  while (x1 != x2 || y1 != y2) {
      drawPixelXY(x1, y1, color);
      int error2 = error * 2;
      if (error2 > -deltaY) {
          error -= deltaY;
          x1 += signX;
      }
      if (error2 < deltaX) {
          error += deltaX;
          y1 += signY;
      }
  }
}

void drawLineF(float x1, float y1, float x2, float y2, CRGB color){
  float deltaX = std::abs(x2 - x1);
  float deltaY = std::abs(y2 - y1);
  float error = deltaX - deltaY;

  float signX = x1 < x2 ? 0.5 : -0.5;
  float signY = y1 < y2 ? 0.5 : -0.5;

  while (true) {
      if ((signX > 0 && x1 > x2+signX) || (signX < 0 && x1 < x2+signX)) break;
      if ((signY > 0 && y1 > y2+signY) || (signY < 0 && y1 < y2+signY)) break;
      drawPixelXYF(x1, y1, color);
      float error2 = error;
      if (error2 > -deltaY) {
          error -= deltaY;
          x1 += signX;
      }
      if (error2 < deltaX) {
          error += deltaX;
          y1 += signY;
      }
  }
}

void drawCircle(int x0, int y0, int radius, CRGB color){
  int a = radius, b = 0;
  int radiusError = 1 - a;

  if (radius == 0) {
    drawPixelXY(x0, y0, color);
    return;
  }

  while (a >= b)  {
    drawPixelXY(a + x0, b + y0, color);
    drawPixelXY(b + x0, a + y0, color);
    drawPixelXY(-a + x0, b + y0, color);
    drawPixelXY(-b + x0, a + y0, color);
    drawPixelXY(-a + x0, -b + y0, color);
    drawPixelXY(-b + x0, -a + y0, color);
    drawPixelXY(a + x0, -b + y0, color);
    drawPixelXY(b + x0, -a + y0, color);
    b++;
    if (radiusError < 0) {
      radiusError += 2 * b + 1;
    } else {
      a--;
      radiusError += 2 * (b - a + 1);
    }
  }
}

void drawCircleF(float x0, float y0, float radius, CRGB color) {
  float x = 0, y = radius, error = 0;
  float delta = 1 - 2 * radius;

  while (y >= 0) {
    drawPixelXYF(x0 + x, y0 + y, color);
    drawPixelXYF(x0 + x, y0 - y, color);
    drawPixelXYF(x0 - x, y0 + y, color);
    drawPixelXYF(x0 - x, y0 - y, color);
    error = 2 * (delta + y) - 1;
    if (delta < 0 && error <= 0) {
      ++x;
      delta += 2 * x + 1;
      continue;
    }
    error = 2 * (delta - x) - 1;
    if (delta > 0 && error > 0) {
      --y;
      delta += 1 - 2 * y;
      continue;
    }
    ++x;
    delta += 2 * (x - y);
    --y;
  }
}
*/

// получить номер пикселя в ленте по координатам
// AI: расчёт по параметрам матрицы; результат кэшируется в pixelMap (см. buildPixelMap)
int16_t calcPixelNumber(int8_t x, int8_t y) {

  if (x < 0 || x >= pWIDTH || y < 0 || y >= pHEIGHT) return -1;

  uint8_t xx,yy,ww,sx,sy,mx,my,mw;
  int16_t snum,num;

  if (sMATRIX_TYPE == 0 || sMATRIX_TYPE == 1) {

    // --------------------------------------------------
    // Матрица состоит из одного сегмента, адресация по углу подключения, типу, направлению
    // --------------------------------------------------

    if (mWIDTH == 1 && mHEIGHT == 1) {
      xx = THIS_X(x, y);
      yy = THIS_Y(x, y);
      ww = THIS_W();

      return (yy % 2 == 0 || sMATRIX_TYPE == 1)
          ? yy * ww + xx // если чётная строка
          : yy * ww + ww - xx - 1; // если нечётная строка
    }

    // --------------------------------------------------
    // Матрица - сборная, состоит из нескольких сегментов, адресация по углу подключения, типу, направлению
    // --------------------------------------------------

    sx = x / sWIDTH;    // номер сегмента по ширине
    sy = y / sHEIGHT;   // номер сегмента по высоте
    x = x % sWIDTH;     // позиция x относительно сегмента
    y = y % sHEIGHT;    // позиция y относительно сегмента

    // Номер сегмента в последовательности сборной матрицы
    mx = THIS_SX(sx, sy);
    my = THIS_SY(sx, sy);
    mw = THIS_SW();

    snum = (my % 2 == 0 || mTYPE == 1)
        ? my * mw + mx           // если чётная строка мета-матрицы
        : my * mw + mw - mx - 1; // если нечётная строка мета-матрицы

    // Номер дода в сегменте
    xx = THIS_X(x, y);
    yy = THIS_Y(x, y);
    ww = THIS_W();

    num = (yy % 2 == 0 || sMATRIX_TYPE == 1)
        ? yy * ww + xx           // если чётная строка
        : yy * ww + ww - xx - 1; // если нечётная строка

    return snum * sWIDTH * sHEIGHT + num;
  }

  if (sMATRIX_TYPE == 2) {
    int16_t index = -1;
    int16_t arrIndex = x + (pHEIGHT - y - 1) * pWIDTH;
    // --------------------------------------------------
    // Адресация диодов с сипользованием карты индексов
    // --------------------------------------------------
    #if (MATRIX_INDEX == 1)
      // Карта индексов загружена из файла в массив int16_t* imap[]
      if (imap != NULL && x >= 0 && x < pWIDTH && y >= 0 && y < pHEIGHT && arrIndex < NUM_LEDS) {
        index = imap[arrIndex];
      }
    #else
      // Карта индексов размещена в скетче в файле index_map.ino как массив const int16_t PROGMEM imap[]
      if (x >= 0 && x < pWIDTH && y >= 0 && y < pHEIGHT && arrIndex < NUM_LEDS) {
        index = pgm_read_word(&(imap[arrIndex]));
      }
    #endif
    return (index >= 0 && index < NUM_LEDS) ? index : -1;
  }

  return -1;
}

// Расчёт полных размеров матрицы по текущим параметрам адресации (sMATRIX_TYPE, sWIDTH/sHEIGHT,
// mWIDTH/mHEIGHT, mapWIDTH/mapHEIGHT). Единая точка расчёта: вызывается при загрузке настроек
// (loadSettings) и при откате типа адресации "карта индексов" -> "зигзаг" в setup(), когда файл
// карты индексов отсутствует или не читается - иначе pWIDTH/pHEIGHT/NUM_LEDS остались бы от карты
// индексов (mapWIDTH x mapHEIGHT), а номера диодов считались бы уже по зигзагу (выход за границы leds[])
void calcMatrixSizes() {
  if (sMATRIX_TYPE == 2) {
    pWIDTH  = mapWIDTH;
    pHEIGHT = mapHEIGHT;
  } else {
    pWIDTH  = sWIDTH * mWIDTH;
    pHEIGHT = sHEIGHT * mHEIGHT;
  }

  NUM_LEDS = (uint16_t)pWIDTH * pHEIGHT;
  maxDim   = max(pWIDTH, pHEIGHT);
  minDim   = min(pWIDTH, pHEIGHT);

  // AI: xyMap (a_def_soft.h) создан при статической инициализации с заводскими pWIDTH/pHEIGHT -
  // AI: пересоздаём после пересчёта геометрии, чтобы объект маппинга соответствовал текущей матрице
  xyMap = XYMap::constructWithUserFunction(pWIDTH, pHEIGHT, XY, 0);
}

// AI: кэш готовых номеров пикселей (pWIDTH * pHEIGHT значений int16_t) - убирает расчёт маппинга
// на каждом обращении (drawPixelXY, getPixColorXY, эффекты). Строится при старте в buildPixelMap()
// после загрузки настроек и отката sMATRIX_TYPE (в setup); геометрия матрицы в работе не меняется (команда $2 - с перезагрузкой).
// На ESP8266 кэш отключён: в потоке E1.31 свободной кучи остаётся ~10 КБ, дополнительный буфер
// (pWIDTH * pHEIGHT * 2 байт, для 32x16 - 1 КБ) приводил к OOM ("Unhandled C++ exception: OOM")
// при параллельных HTTP-запросах Web-интерфейса.
#if defined(ESP8266)
  #define PIXEL_MAP_ENABLED 0
#else
  #define PIXEL_MAP_ENABLED 1
#endif

int16_t *pixelMap = nullptr;

void buildPixelMap() {
  free(pixelMap);
  pixelMap = nullptr;
  #if (PIXEL_MAP_ENABLED == 1)
    // При адресации по карте индексов (sMATRIX_TYPE == 2) кэш не нужен: номер диода берётся
    // напрямую из карты (ветка 2 calcPixelNumber), дублировать её в куче смысла нет
    if (sMATRIX_TYPE == 2) return;
    pixelMap = (int16_t*)malloc(pWIDTH * pHEIGHT * sizeof(int16_t));
    if (pixelMap == nullptr) return;        // нет памяти - будем считать как раньше, через calcPixelNumber()

    for (uint8_t y = 0; y < pHEIGHT; y++) {
      for (uint8_t x = 0; x < pWIDTH; x++) {
        pixelMap[y * pWIDTH + x] = calcPixelNumber(x, y);
      }
    }
  #endif
}

// AI: получить номер пикселя в ленте по координатам (из кэша pixelMap, если он создан)
int16_t getPixelNumber(int8_t x, int8_t y) {
  if (x < 0 || x >= pWIDTH || y < 0 || y >= pHEIGHT) return -1;
  return pixelMap ? pixelMap[y * pWIDTH + x] : calcPixelNumber(x, y);
}

uint8_t THIS_X(uint8_t x, uint8_t y) {
    /*
        CONNECTION_ANGLE; // угол подключения: 0 - левый нижний, 1 - левый верхний, 2 - правый верхний, 3 - правый нижний
        STRIP_DIRECTION;  // направление ленты из угла: 0 - вправо, 1 - вверх, 2 - влево, 3 - вниз
     */
    if (sCONNECTION_ANGLE == 0 && sSTRIP_DIRECTION == 0) return x;
    if (sCONNECTION_ANGLE == 0 && sSTRIP_DIRECTION == 1) return y;
    if (sCONNECTION_ANGLE == 1 && sSTRIP_DIRECTION == 0) return x;
    if (sCONNECTION_ANGLE == 1 && sSTRIP_DIRECTION == 3) return sHEIGHT - y - 1;
    if (sCONNECTION_ANGLE == 2 && sSTRIP_DIRECTION == 2) return sWIDTH - x - 1;
    if (sCONNECTION_ANGLE == 2 && sSTRIP_DIRECTION == 3) return sHEIGHT - y - 1;
    if (sCONNECTION_ANGLE == 3 && sSTRIP_DIRECTION == 2) return sWIDTH - x - 1;
    if (sCONNECTION_ANGLE == 3 && sSTRIP_DIRECTION == 1) return y;
    return x;
}

uint8_t THIS_Y(uint8_t x, uint8_t y) {
    /*
        CONNECTION_ANGLE; // угол подключения: 0 - левый нижний, 1 - левый верхний, 2 - правый верхний, 3 - правый нижний
        STRIP_DIRECTION;  // направление ленты из угла: 0 - вправо, 1 - вверх, 2 - влево, 3 - вниз
     */
    if (sCONNECTION_ANGLE == 0 && sSTRIP_DIRECTION == 0) return y;
    if (sCONNECTION_ANGLE == 0 && sSTRIP_DIRECTION == 1) return x;
    if (sCONNECTION_ANGLE == 1 && sSTRIP_DIRECTION == 0) return sHEIGHT - y - 1;
    if (sCONNECTION_ANGLE == 1 && sSTRIP_DIRECTION == 3) return x;
    if (sCONNECTION_ANGLE == 2 && sSTRIP_DIRECTION == 2) return sHEIGHT - y - 1;
    if (sCONNECTION_ANGLE == 2 && sSTRIP_DIRECTION == 3) return sWIDTH - x - 1;
    if (sCONNECTION_ANGLE == 3 && sSTRIP_DIRECTION == 2) return y;
    if (sCONNECTION_ANGLE == 3 && sSTRIP_DIRECTION == 1) return sWIDTH - x - 1;
    return y;
}

uint8_t THIS_W() {
    /*
        CONNECTION_ANGLE; // угол подключения: 0 - левый нижний, 1 - левый верхний, 2 - правый верхний, 3 - правый нижний
        STRIP_DIRECTION;  // направление ленты из угла: 0 - вправо, 1 - вверх, 2 - влево, 3 - вниз
     */
    if (sCONNECTION_ANGLE == 0 && sSTRIP_DIRECTION == 0) return sWIDTH;
    if (sCONNECTION_ANGLE == 0 && sSTRIP_DIRECTION == 1) return sHEIGHT;
    if (sCONNECTION_ANGLE == 1 && sSTRIP_DIRECTION == 0) return sWIDTH;
    if (sCONNECTION_ANGLE == 1 && sSTRIP_DIRECTION == 3) return sHEIGHT;
    if (sCONNECTION_ANGLE == 2 && sSTRIP_DIRECTION == 2) return sWIDTH;
    if (sCONNECTION_ANGLE == 2 && sSTRIP_DIRECTION == 3) return sHEIGHT;
    if (sCONNECTION_ANGLE == 3 && sSTRIP_DIRECTION == 2) return sWIDTH;
    if (sCONNECTION_ANGLE == 3 && sSTRIP_DIRECTION == 1) return sHEIGHT;
    return sWIDTH;
}

uint8_t THIS_SX(uint8_t x, uint8_t y) {
    /*
        CONNECTION_ANGLE; // угол подключения: 0 - левый нижний, 1 - левый верхний, 2 - правый верхний, 3 - правый нижний
        STRIP_DIRECTION;  // направление ленты из угла: 0 - вправо, 1 - вверх, 2 - влево, 3 - вниз
     */
    if (mANGLE == 0 && mDIRECTION == 0) return x;
    if (mANGLE == 0 && mDIRECTION == 1) return y;
    if (mANGLE == 1 && mDIRECTION == 0) return x;
    if (mANGLE == 1 && mDIRECTION == 3) return mHEIGHT - y - 1;
    if (mANGLE == 2 && mDIRECTION == 2) return mWIDTH - x - 1;
    if (mANGLE == 2 && mDIRECTION == 3) return mHEIGHT - y - 1;
    if (mANGLE == 3 && mDIRECTION == 2) return mWIDTH - x - 1;
    if (mANGLE == 3 && mDIRECTION == 1) return y;
    return x;
}

uint8_t THIS_SY(uint8_t x, uint8_t y) {
    /*
        CONNECTION_ANGLE; // угол подключения: 0 - левый нижний, 1 - левый верхний, 2 - правый верхний, 3 - правый нижний
        STRIP_DIRECTION;  // направление ленты из угла: 0 - вправо, 1 - вверх, 2 - влево, 3 - вниз
     */
    if (mANGLE == 0 && mDIRECTION == 0) return y;
    if (mANGLE == 0 && mDIRECTION == 1) return x;
    if (mANGLE == 1 && mDIRECTION == 0) return mHEIGHT - y - 1;
    if (mANGLE == 1 && mDIRECTION == 3) return x;
    if (mANGLE == 2 && mDIRECTION == 2) return mHEIGHT - y - 1;
    if (mANGLE == 2 && mDIRECTION == 3) return mWIDTH - x - 1;
    if (mANGLE == 3 && mDIRECTION == 2) return y;
    if (mANGLE == 3 && mDIRECTION == 1) return mWIDTH - x - 1;
    return y;
}

uint8_t THIS_SW() {
    /*
        CONNECTION_ANGLE; // угол подключения: 0 - левый нижний, 1 - левый верхний, 2 - правый верхний, 3 - правый нижний
        STRIP_DIRECTION;  // направление ленты из угла: 0 - вправо, 1 - вверх, 2 - влево, 3 - вниз
     */
    if (mANGLE == 0 && mDIRECTION == 0) return mWIDTH;
    if (mANGLE == 0 && mDIRECTION == 1) return mHEIGHT;
    if (mANGLE == 1 && mDIRECTION == 0) return mWIDTH;
    if (mANGLE == 1 && mDIRECTION == 3) return mHEIGHT;
    if (mANGLE == 2 && mDIRECTION == 2) return mWIDTH;
    if (mANGLE == 2 && mDIRECTION == 3) return mHEIGHT;
    if (mANGLE == 3 && mDIRECTION == 2) return mWIDTH;
    if (mANGLE == 3 && mDIRECTION == 1) return mHEIGHT;
    return mWIDTH;
}

// функция плавного угасания цвета для всех пикселей
void fader(uint8_t step) {
  if (leds == nullptr) return;
  // AI: проход по массиву leds[] напрямую (без getPixelNumber/getPixColor на каждый пиксель)
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    CRGB &p = leds[i];
    if (p.r >= 8 || p.g >= 8 || p.b >= 8) p.fadeToBlackBy(step);
    else p = CRGB(0, 0, 0);
  }
}

void fadePixel(uint8_t i, uint8_t j, uint8_t step) {     // новый фейдер
  if (leds == nullptr) return;
  int16_t pixelNum = getPixelNumber(i, j);
  if (pixelNum < 0) return;

  CRGB &p = leds[pixelNum];
  if (p.r >= 8 || p.g >= 8 || p.b >= 8) p.fadeToBlackBy(step);
  else p = CRGB(0, 0, 0);
}

// AI: значение одной hex-цифры (для не-hex символов 0 - вызывается только после isHexChar)
static inline uint8_t hexNibble(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return 0;
}

// AI: проверка, что символ - hex-цифра
static inline bool isHexChar(char c) {
  return (c >= '0' && c <= '9') ||
         (c >= 'A' && c <= 'F') ||
         (c >= 'a' && c <= 'f');
}

// AI: разбор HEX-строки по индексам исходного String (без промежуточных копий и toUpperCase):
// AI: обрезка пробелов, снятие префикса '#' / '0X' / '0x', затем до 8 hex-цифр до первого постороннего символа
static void parseHexSpan(const String &str, uint32_t &start, uint32_t &len) {
  uint32_t end = str.length();
  start = 0;

  // AI: обрезка пробелов
  while (start < end && (uint8_t)str[start] <= ' ') start++;
  while (end > start && (uint8_t)str[end - 1] <= ' ') end--;

  // AI: снятие префикса
  if (start < end && str[start] == '#') {
    start++;
  } else if (end - start >= 2 &&
             str[start] == '0' &&
             (str[start + 1] == 'X' || str[start + 1] == 'x')) {
    start += 2;
  }

  // AI: обрезка пробелов после префикса
  while (start < end && (uint8_t)str[start] <= ' ') start++;

  // AI: hex-цифры
  uint32_t pos = start;

  while (pos < end && pos - start < 8 && isHexChar(str[pos])) {
    pos++;
  }

  len = pos - start;
}

// AI: hex-цифры из диапазона [start, start+len) -> цвет RRGGBB: короткие значения дополняются нулями слева,
// AI: старшие цифры сверх 6 (альфа-канал 8-значной записи и т.п.) отбрасываются
static uint32_t hexToColor(const String &str, uint32_t start, uint32_t len) {
  if (len > 6) len = 6;

  uint32_t color = 0;

  for (uint32_t i = 0; i < len; i++) {
    color = (color << 4) | hexNibble(str[start + i]);
  }

  return color;
}

// hex string to uint32_t
uint32_t HEXtoInt(const String &sValue) {
  uint32_t start, len;
  parseHexSpan(sValue, start, len);

  return hexToColor(sValue, start, len);
}

// AI: преобразование цвета, вводимого в Web-интерфейсе (поля/макросы/команды), - в отличие от HEXtoInt()
// AI: разворачивает короткую запись CSS: '#RGB' -> '#RRGGBB', '#RGBA' -> '#RRGGBBAA' (альфа отбрасывается,
// AI: как и у 8-значной формы); допускаются '#' / '0X' / '0x' в начале, пробелы и завершающий мусор (';' в команде)
uint32_t HEXtoIntWeb(const String &sValue) {
  uint32_t start, len;
  parseHexSpan(sValue, start, len);

  // AI: короткая запись CSS: RGB / RGBA - каждый разряд дублируется, альфа отбрасывается
  if (len == 3 || len == 4) {
    uint32_t color = 0;

    for (uint8_t i = 0; i < 3; i++) {
      uint8_t value = hexNibble(sValue[start + i]);
      color = (color << 8) | (value << 4) | value;
    }

    return color;
  }

  return hexToColor(sValue, start, len);
}

// AI: uint32_t -> 6-значная HEX-строка (верхний регистр) через буфер на стеке, без String(value, HEX) и toUpperCase
String IntToHex(uint32_t value) {
  static const char hexDigits[] = "0123456789ABCDEF";

  char buffer[7];

  value &= 0xFFFFFF;

  for (int8_t i = 5; i >= 0; i--) {
    buffer[i] = hexDigits[value & 0x0F];
    value >>= 4;
  }

  buffer[6] = '\0';

  return String(buffer);
}

// AI: uint32_t -> HEX-строка указанной длины n (младшие n цифр, при нехватке - нули слева)
String IntToHex(uint32_t value, uint8_t n) {
  static const char hexDigits[] = "0123456789ABCDEF";

  if (n == 0) return String();

  char buffer[8];
  uint8_t digits = 0;

  // AI: выделение HEX-цифр
  do {
    buffer[digits++] = hexDigits[value & 0x0F];
    value >>= 4;
  } while (value && digits < 8);

  String result;
  result.reserve(n);

  // AI: нули слева
  for (uint16_t i = digits; i < n; i++) {
    result += '0';
  }

  // AI: оставить только n младших цифр
  uint8_t first = (digits > n) ? digits - n : 0;

  for (uint8_t i = digits; i > first; ) {
    result += buffer[--i];
  }

  return result;
}

// AI: подсчёт токенов за один проход по исходной строке (без копии String)
uint32_t CountTokens(const String &str, char separator) {
  uint32_t start = 0;
  uint32_t end = str.length();

  // AI: обрезка внешних пробелов
  while (start < end && (uint8_t)str[start] <= ' ') start++;
  while (end > start && (uint8_t)str[end - 1] <= ' ') end--;

  if (start == end) return 0;

  uint32_t count = 1;

  for (uint32_t i = start; i < end; i++) {
    if (str[i] == separator) count++;
  }

  return count;
}

// AI: выборка токена (index с 1) за один проход; при выходе index за диапазон возвращается исходная строка
String GetToken(const String &str, uint32_t index, char separator) {
  if (index == 0) return str;

  uint32_t start = 0;
  uint32_t end = str.length();

  // AI: обрезка внешних пробелов
  while (start < end && (uint8_t)str[start] <= ' ') start++;
  while (end > start && (uint8_t)str[end - 1] <= ' ') end--;

  if (start == end) return str;

  uint32_t current = 1;
  uint32_t tokenStart = start;

  // AI: один проход
  for (uint32_t i = start; i < end; i++) {
    if (str[i] == separator) {
      if (current == index) {
        return str.substring(tokenStart, i);
      }

      current++;
      tokenStart = i + 1;
    }
  }

  if (current == index) {
    return str.substring(tokenStart, end);
  }

  return str;
}

uint32_t getColorInt(CRGB color) {
  return color.r << 16 | color.g << 8 | color.b;
}

// Вычисление значения яркости эффектов по отношению к общей яркости
// Общая яркость регулируется через FastLED.setBrightness();
// Вычисленная яркость эффекта влияет на компонент яркости V в модели HCSV
uint8_t getBrightnessCalculated([[maybe_unused]] uint8_t brightness, uint8_t contrast) {
  // В данном варианте общая яркость не учитывается в расчете
  return map8(contrast, 16, 255);
}

String getMonthString(uint8_t month) {
  String sMnth;
  switch (month) {
    case  1: sMnth = FPSTR(SMonth_01); break;
    case  2: sMnth = FPSTR(SMonth_02); break;
    case  3: sMnth = FPSTR(SMonth_03); break;
    case  4: sMnth = FPSTR(SMonth_04); break;
    case  5: sMnth = FPSTR(SMonth_05); break;
    case  6: sMnth = FPSTR(SMonth_06); break;
    case  7: sMnth = FPSTR(SMonth_07); break;
    case  8: sMnth = FPSTR(SMonth_08); break;
    case  9: sMnth = FPSTR(SMonth_09); break;
    case 10: sMnth = FPSTR(SMonth_10); break;
    case 11: sMnth = FPSTR(SMonth_11); break;
    case 12: sMnth = FPSTR(SMonth_12); break;
    default: sMnth = "";                break;
  }
  return sMnth;
}

String getMonthShortString(uint8_t month) {
  String sMnth;
  switch (month) {
    case  1: sMnth = FPSTR(SMnth_01); break;
    case  2: sMnth = FPSTR(SMnth_02); break;
    case  3: sMnth = FPSTR(SMnth_03); break;
    case  4: sMnth = FPSTR(SMnth_04); break;
    case  5: sMnth = FPSTR(SMnth_05); break;
    case  6: sMnth = FPSTR(SMnth_06); break;
    case  7: sMnth = FPSTR(SMnth_07); break;
    case  8: sMnth = FPSTR(SMnth_08); break;
    case  9: sMnth = FPSTR(SMnth_09); break;
    case 10: sMnth = FPSTR(SMnth_10); break;
    case 11: sMnth = FPSTR(SMnth_11); break;
    case 12: sMnth = FPSTR(SMnth_12); break;
    default: sMnth = "";               break;
  }
  return sMnth;
}

String getWeekdayString(uint8_t wd) {
  String str;
  switch (wd) {
    case  1: str = FPSTR(SDayFull_1); break;
    case  2: str = FPSTR(SDayFull_2); break;
    case  3: str = FPSTR(SDayFull_3); break;
    case  4: str = FPSTR(SDayFull_4); break;
    case  5: str = FPSTR(SDayFull_5); break;
    case  6: str = FPSTR(SDayFull_6); break;
    case  7: str = FPSTR(SDayFull_7); break;
    default: str = "";                 break;
  }
  return str;
}

String getWeekdayShortString(uint8_t wd) {
  String str;
  switch (wd) {
    case  1: str = FPSTR(SDayShort_1); break;
    case  2: str = FPSTR(SDayShort_2); break;
    case  3: str = FPSTR(SDayShort_3); break;
    case  4: str = FPSTR(SDayShort_4); break;
    case  5: str = FPSTR(SDayShort_5); break;
    case  6: str = FPSTR(SDayShort_6); break;
    case  7: str = FPSTR(SDayShort_7); break;
    default: str = "";                  break;
  }
  return str;
}

String getWeekdayShortShortString(uint8_t wd) {
  String str;
  switch (wd) {
    case  1: str = FPSTR(SDayShrt_1); break;
    case  2: str = FPSTR(SDayShrt_2); break;
    case  3: str = FPSTR(SDayShrt_3); break;
    case  4: str = FPSTR(SDayShrt_4); break;
    case  5: str = FPSTR(SDayShrt_5); break;
    case  6: str = FPSTR(SDayShrt_6); break;
    case  7: str = FPSTR(SDayShrt_7); break;
    default: str = "";                 break;
  }
  return str;
}

// ---------- Склонение числительных остатка времени -----------

String WriteDays(uint16_t iDays) {
  uint16_t iDays2 = (iDays / 10) % 10;
  iDays = iDays %10;
  if (iDays2 == 1) return FPSTR(SDayForm_1);                        // F(" дней")
  if (iDays  == 1) return FPSTR(SDayForm_2);                        // F(" день")
  if (iDays  >= 2 && iDays <= 4) return FPSTR(SDayForm_3);          // F(" дня")
  return FPSTR(SDayForm_1);                                         // F(" дней")
}

String WriteHours(uint8_t iHours) {
  if (iHours == 1 || iHours == 21) return FPSTR(SHourForm_1);                                     // F(" час")
  if ((iHours >= 2 && iHours <= 4) || (iHours >= 22 && iHours <= 24))return FPSTR(SHourForm_2);   // F(" часа")
  return FPSTR(SHourForm_3);                                                                      // F(" часов")
}

String WriteMinutes(uint8_t iMinutes){
  if (iMinutes >= 5 && iMinutes <= 20) return FPSTR(SMinuteForm_1);  // F(" минут")
  iMinutes = iMinutes %10;
  if (iMinutes == 1) return FPSTR(SMinuteForm_2);                    // F(" минута")
  if (iMinutes >= 2 && iMinutes <= 4) return FPSTR(SMinuteForm_3);   // F(" минуты")
  return FPSTR(SMinuteForm_1);                                       // F(" минут")
}

String WriteSeconds(uint8_t iSeconds){
  if (iSeconds >= 5 && iSeconds <= 20) return FPSTR(SSecondForm_1);  // F(" секунд")
  iSeconds = iSeconds %10;
  if (iSeconds == 1) return FPSTR(SSecondForm_2);                    // F(" секунда")
  if (iSeconds >= 2 && iSeconds <= 4) return FPSTR(SSecondForm_3);   // F(" секунды")
  return FPSTR(SSecondForm_1);                                       // F(" секунд")
}

// ------------------------- CRC16 -------------------------

uint16_t getCrc16(uint8_t * data, uint16_t len)
{
    uint8_t lo;
    union
    {
        uint16_t value;
        struct { uint8_t lo, hi; } bytes;
    } crc;

    crc.value = 0xFFFF;

    while ( len-- )
    {
        lo = crc.bytes.lo;
        crc.bytes.lo = crc.bytes.hi;
        crc.bytes.hi = lo ^ *data++;

        uint8_t mask = 1;

        if ( crc.bytes.hi & mask ) crc.value ^= 0x0240;
        if ( crc.bytes.hi & ( mask << 1 ) ) crc.value ^= 0x0480;
        if ( crc.bytes.hi & ( mask << 2 ) ) crc.bytes.hi ^= 0x09;
        if ( crc.bytes.hi & ( mask << 3 ) ) crc.bytes.hi ^= 0x12;
        if ( crc.bytes.hi & ( mask << 4 ) ) crc.bytes.hi ^= 0x24;
        if ( crc.bytes.hi & ( mask << 5 ) ) crc.bytes.hi ^= 0x48;
        if ( crc.bytes.hi & ( mask << 6 ) ) crc.bytes.hi ^= 0x90;
        if ( crc.bytes.hi & ( mask << 7 ) ) crc.value ^= 0x2001;
    }

    return crc.value;
}

uint8_t getCrc8(uint8_t * data, uint16_t len) {
  uint16_t crc16 = getCrc16(data, len);
  return (uint8_t)(((crc16 & 0xff) ^ ((crc16 >> 8) & 0xff)) & 0xff);
}

// Перенос координаты по X с учётом отрицательных значений. При x < -pWIDTH прежняя формула
// (x + pWIDTH) % pWIDTH давала отрицательный остаток, приведённый к uint8_t -> большое значение
// (выход за границы буферов у потребителей, например noise3d[] в эффектах). Здесь - модульная
// арифметика: результат всегда в [0, pWIDTH); при pWIDTH == 0 - 0 (защита от деления на ноль)
uint8_t wrapX(int8_t x) {
  if (pWIDTH == 0) return 0;
  int16_t v = x % (int16_t)pWIDTH;
  if (v < 0) v += pWIDTH;
  return (uint8_t)v;
}

// Перенос координаты по Y (см. wrapX)
uint8_t wrapY(int8_t y) {
  if (pHEIGHT == 0) return 0;
  int16_t v = y % (int16_t)pHEIGHT;
  if (v < 0) v += pHEIGHT;
  return (uint8_t)v;
}

// Сдвиг всей матрицы вниз
void shiftDown() {
  if (leds == nullptr) return;
  // AI: перенос по номерам пикселей напрямую (без drawPixelXY/getPixColorXY на каждый пиксель)
  for (uint8_t x = 0; x < pWIDTH; x++) {
    for (uint8_t y = 0; y < pHEIGHT - 1; y++) {
      int16_t dst = getPixelNumber(x, y);
      int16_t src = getPixelNumber(x, y + 1);
      if (dst >= 0) leds[dst] = (src >= 0) ? leds[src] : CRGB(0, 0, 0);
    }
  }
}

// Сдвиг всей матрицы вверх
void shiftUp() {
  if (leds == nullptr) return;
  for (uint8_t x = 0; x < pWIDTH; x++) {
    for (uint8_t y = pHEIGHT - 1; y > 0; y--) {      // AI: сверху вниз, чтобы не затереть источник
      int16_t dst = getPixelNumber(x, y);
      int16_t src = getPixelNumber(x, y - 1);
      if (dst >= 0) leds[dst] = (src >= 0) ? leds[src] : CRGB(0, 0, 0);
    }
  }
}

// Сдвиг всей матрицы по диагонали
void shiftDiag() {
  if (leds == nullptr) return;
  for (uint8_t y = 0; y < pHEIGHT - 1; y++) {
    for (uint8_t x = pWIDTH - 1; x > 0; x--) {       // AI: справа налево, чтобы не затереть источник
      int16_t dst = getPixelNumber(x, y);
      int16_t src = getPixelNumber(x - 1, y + 1);
      if (dst >= 0) leds[dst] = (src >= 0) ? leds[src] : CRGB(0, 0, 0);
    }
  }
}

String padRight(const String &str, uint8_t cnt) {
  uint16_t len = str.length();
  if (len >= cnt) return str;
  char data[cnt + 1];
  memset(data, ' ', cnt);
  data[cnt] = '\0';
  strcpy(data, str.c_str());
  data[len] = ' ';
  return String(data);
}

String padLeft(const String &str, uint8_t cnt) {
  uint16_t len = str.length();
  if (len >= cnt) return str;
  char data[cnt + 1];
  memset(data, ' ', cnt);
  data[cnt] = '\0';
  strcpy(&data[cnt - len], str.c_str());
  return String(data);
}

// AI: число с ведущими нулями до ширины cnt; snprintf в буфер на стеке (было: String fmt + sprintf),
// AI: cnt ограничен 11 - иначе переполнение буфера data[12]
String padNum(int16_t num, uint8_t cnt) {
  if (cnt > 11) cnt = 11;
  char data[12];
  snprintf(data, sizeof(data), "%0*d", static_cast<int>(cnt), static_cast<int>(num));
  return String(data);
}

// AI: дата/время строкой "dd.mm.yyyy hh:mm:ss" одним snprintf (было: 6 вызовов padNum + склейка String)
String getDateTimeString(time_t t) {
  char buf[24];
  snprintf(
    buf,
    sizeof(buf),
    "%02u.%02u.%04u %02u:%02u:%02u",
    static_cast<unsigned>(day(t)),
    static_cast<unsigned>(month(t)),
    static_cast<unsigned>(year(t)),
    static_cast<unsigned>(hour(t)),
    static_cast<unsigned>(minute(t)),
    static_cast<unsigned>(second(t))
  );
  return String(buf);
}

// ------------------------ Отправка значений в WEB ------------------------

void notifyUnknownCommand(const String& text) {

  String tmp(F("неизвестная команда '"));
  tmp += text; tmp += '\'';
  SendWeb(tmp, TOPIC_ERR);
}

// Отправка в WEB канал - текущие значения переменных
void SendCurrentState(String& keys) {

  // Эта функция SendCurrentState() вызывается из одного места, после вызова стрка changed_keys, передаваемая сюда по адресу обнуляется
  // Поэтому мы можем не создавать ноаве копии строки, а изменять ее каа нам нужно тут - все равно по вызоде из функции она будет обнклена
  // Если строка начинается с '|' - удалить начальный '|'
  // Если строка заканчивается с '|' - удалить последний '|'
  if (keys.charAt(0) == '|') keys.setCharAt(0,' ');
  if (keys.charAt(keys.length() - 1) == '|') keys.setCharAt(keys.length() - 1, ' ');
  keys.trim();

  int16_t pos_start = 0;
  int16_t pos_end = keys.indexOf('|', pos_start);
  int16_t len = keys.length();
  if (pos_end < 0) pos_end = len;

  String key; key.reserve(6);
  String s_tmp; s_tmp.reserve(OUT_CMD_SIZE);

  // Строка keys содержит ключи запрашиваемых данных, разделенных знаком '|', например "CE|CC|CO|CK|NC|SC|C1|DC|DD|DI|NP|NT|NZ|NS|DW|OF"
  while (pos_start < len && pos_end >= pos_start) {
    if (pos_end > pos_start) {
      key = keys.substring(pos_start, pos_end);
      if (key.length() > 0) {
        s_tmp = getStateValue(key, thisMode, true);
        SendWebKey(key, s_tmp);
      }
    }
    yield();
    pos_start = pos_end + 1;
    pos_end = keys.indexOf('|', pos_start);
    if (pos_end < 0) pos_end = len;
  }
}

String pinName(int8_t pin) {
  #if defined(ESP8266)
    switch (pin) {
      case 16: return String(F("D0")); /* D0     */
      case  5: return String(F("D1")); /* D1     */
      case  4: return String(F("D2")); /* D2     */
      case  0: return String(F("D3")); /* D3     */
      case  2: return String(F("D4")); /* D4     */
      case 14: return String(F("D5")); /* D5     */
      case 12: return String(F("D6")); /* D6     */
      case 13: return String(F("D7")); /* D7     */
      case 15: return String(F("D8")); /* D8     */
      #if defined(RX)
      case  3: return String(F("RX")); /* D9/RX  */
      case  1: return String(F("TX")); /* D10/TX */
      #else
      case  3: return String(F("D9")); /* D9/RX  */
      case  1: return String(F("D10"));/* D10/TX */
      #endif
      default: return String("N/A");
     }
  #endif
  #if defined(ESP32)
    // Для ESP32 безопасное подключение ленты к следующим пинам GPIO:
    // 1,2,3,4,5,12,13,14,15,16,17,18,19,21,22,23,25,26,27
    // 1/TX, 3/RX - если включен отладочный вывод в COM-порт - лента работать не будет
    // 21/SDA, 22/SCL - шина I2С - предпочтительна для использования TM1637
    String str;
    if (pin >=0) {
      str += F("G");
      str += pin;
    } else {
      str += F("N/A");
    }
    return str;
  #else
    return String(F("N/A"));
  #endif
}

void InitializeQueues() {
  // cmdQueue - массив строк. Каждое присвоение элементу массива строки входящей команды приводит к выделению
  // памяти под строку в Heap, если длина строки помещаемой в элемент очереди больше уже выделенного размера буфера.
  // Память не используется повторно, а выделяется заново в новом участке. Это приводит к фрагментации Heap и
  // невозможности выделить большой целый кусок памяти из-за фрагментации
  // Попытка - изначально зарезервировать память под массив очереди строк входящих команд
  // Если новая команда (длина строки) менее зарезервированной - будет использован тот же кусок памяти без выделения нового
  // Это позволит избежать излишней фрагментации
  if (isQueueInitialized) return;

  int32_t mem_prv, mem_now;
  isQueueInitialized = true;
  mem_prv = ESP.getFreeHeap();

  changed_keys.reserve(90);

  for (uint8_t i = 0; i < QSIZE_IN; i++) {
    cmdQueue[i].reserve(IN_CMD_SIZE);
  }

  mem_now = ESP.getFreeHeap();
  printMemoryDiff(mem_prv, mem_now, F("Резервирование памяти под очередь сообщений:"));
}

void printMemoryDiff(uint32_t mem_prv, uint32_t mem_now, const String& message) {
  DEBUGLN(DELIM_LINE);
  DEBUGLN(message);
  DEBUG(mem_prv); DEBUG(" - "); DEBUG(mem_now); DEBUG(" -> ");  DEBUGLN(mem_prv - mem_now);
  printMemoryInfo();
  DEBUGLN(DELIM_LINE);
}

void printMemoryInfo() {

  uint32_t memFree;
  uint32_t memMaxBlock;

  #if defined(ESP8266)
    uint8_t  memFrag;
    ESP.getHeapStats(&memFree, &memMaxBlock, &memFrag);
  #else
    memFree = ESP.getFreeHeap();
    memMaxBlock = ESP.getMaxAllocHeap();
  #endif

  DEBUG(F("FM: "));
  DEBUG(memFree);
  DEBUG(F("  Max: "));
  DEBUG(memMaxBlock);
  #if defined(ESP8266)
  DEBUG(F("  Frag: ")); DEBUG(memFrag);
  #endif

  DEBUGLN();
}

String MCUType() {
  String mcType(F("Unknown"));
  #if defined(ESP8266)
    // LED_BUILTIN_AUX определен только для "NodeMCU"
    #if defined(LED_BUILTIN_AUX)
      mcType = F("NodeMCU");
    #else
      mcType = F("Wemos d1 mini");
    #endif
  #endif
  #if defined(ESP32)
    #if defined(CONFIG_IDF_TARGET_ESP32S2)
      #if (BOARD_MINI == 1)        // AI: было defined(BOARD_MINI) - 0 тоже считается определённым
      mcType = F("ESP32 S2 mini");
      #else
      mcType = F("ESP32 S2");
      #endif
    #elif defined(CONFIG_IDF_TARGET_ESP32S3)
      #if (BOARD_MINI == 1)
      mcType = F("ESP32 S3 mini");
      #elif (BOARD_ZERO == 1)       // AI: Waveshare ESP32-S3-Zero
      mcType = F("ESP32 S3 zero");
      #else
      mcType = F("ESP32 S3");
      #endif
    #elif defined(CONFIG_IDF_TARGET_ESP32C3)
      #if (BOARD_MINI == 1)
      mcType = F("ESP32 C3 supermini");
      #elif (BOARD_XIAO == 1)       // AI: Seeed XIAO ESP32-C3
      mcType = F("ESP32 C3 xiao");
      #else
      mcType = F("ESP32 C3");
      #endif
    #elif defined(CONFIG_IDF_TARGET_ESP32C5)
      #if (BOARD_MINI == 1)
      mcType = F("ESP32 C5 mini");
      #elif (BOARD_XIAO == 1)       // AI: Seeed XIAO ESP32-C5
      mcType = F("ESP32 C5 xiao");
      #else
      mcType = F("ESP32 C5");
      #endif
    #elif defined(CONFIG_IDF_TARGET_ESP32C6)
      #if (BOARD_MINI == 1)
      mcType = F("ESP32 C6 supermini");
      #elif (BOARD_ZERO == 1)       // AI: Waveshare ESP32-C6-Zero
      mcType = F("ESP32 C6 zero");
      #elif (BOARD_XIAO == 1)       // AI: Seeed XIAO ESP32-C6
      mcType = F("ESP32 C6 xiao");
      #else
      mcType = F("ESP32 C6");
      #endif
    #else
      mcType = F("ESP32");
    #endif
  #endif
  return mcType;
}

String MCUTypeEx() {

  // ESP32 поддерживается следующих версий (и у всех у них свой набор доступных пинови их назначение по GPIO):
  // ESP32                   https://github.com/espressif/arduino-esp32/blob/master/variants/esp32/pins_arduino.h
  // ESP32-S2                https://github.com/espressif/arduino-esp32/blob/master/variants/esp32s2/pins_arduino.h
  // ESP32-S2-mini           https://github.com/espressif/arduino-esp32/blob/master/variants/lolin_s2_mini/pins_arduino.h
  // ESP32-S3                https://github.com/espressif/arduino-esp32/blob/master/variants/esp32s3/pins_arduino.h
  // ESP32-S3-mini           https://github.com/espressif/arduino-esp32/blob/master/variants/lolin_s3_mini/pins_arduino.h
  // ESP32-C3                https://github.com/espressif/arduino-esp32/blob/master/variants/esp32c3/pins_arduino.h
  // ESP32-C3-Supermini      https://github.com/espressif/arduino-esp32/blob/master/variants/nologo_esp32c3_super_mini/pins_arduino.h
  // ESP32-C5                https://github.com/espressif/arduino-esp32/blob/master/variants/esp32c5/pins_arduino.h
  // ESP32-C6                https://github.com/espressif/arduino-esp32/blob/master/variants/esp32c6/pins_arduino.h
  // ESP32-C6-Supermini      https://github.com/espressif/arduino-esp32/blob/master/variants/makergo_c6_supermini/pins_arduino.h

  #if defined(ESP32)
    #if (CONFIG_IDF_TARGET_ESP32)
      return F("ESP32-WROOM-D32 / ESP32-D1-MINI");
    #elif (CONFIG_IDF_TARGET_ESP32S2)
      //  MCU      TX   RX   SDA  SCL  SS  MOSI MISO SCK
      //  S2       43   44    8    9   34   35   37   36
      //  S2-mini  39   37    33   35  12   11    9    8
      #if defined(USB_PRODUCT)
        return USB_PRODUCT;            // LOLIN-S2-MINI
      #else
        // SCL/SDA - это static const uint8_t из варианта ядра (не макрос): сравниваем в рантайме (константы свернет компилятор)
        if (SCL == 35) return F("ESP32-S2-MINI");
        return F("ESP32-S2");
      #endif
    #elif (CONFIG_IDF_TARGET_ESP32S3)
      //  MCU      TX   RX   SDA  SCL  SS  MOSI MISO SCK
      //  S3       43   44    8    9   10   11   13   12
      //  S3-mini  43   44    35  36   10   11   13   12
      //  S3-Zero  43   44   -1   -1   34   35   37   36 (SPI-выводы не разведены на разъёмы платы)
      #if (BOARD_ZERO == 1)
      return F("ESP32-S3-ZERO");
      #else
      if (SCL == 36) return F("ESP32-S3-MINI");
      return F("ESP32-S3");
      #endif
    #elif (CONFIG_IDF_TARGET_ESP32C3)
      //  MCU      TX   RX   SDA  SCL  SS  MOSI MISO SCK
      //  C3       21   20    8    9   7     6    5    4
      //  C3-mini  21   20    8    9   7     6    5    4 (вариант nologo_esp32c3_super_mini - пины те же)
      //  C3-xiao  21   20    6    7  20    10    9    8 (вариант XIAO_ESP32C3)
      #if (BOARD_MINI == 1)
      return F("ESP32-C3-SUPERMINI");
      #elif (BOARD_XIAO == 1)
      return F("ESP32-C3-XIAO");
      #else
      return F("ESP32-C3");
      #endif
    #elif (CONFIG_IDF_TARGET_ESP32C5)
      //  MCU      TX   RX   SDA  SCL  SS  MOSI MISO SCK
      //  C5       11   12    0    1   6     8    9   10
      //  C5-xiao  11   12   23   24   7    10    9    8 (вариант XIAO_ESP32C5)
      #if (BOARD_MINI == 1)
      return F("ESP32-C5-MINI");
      #elif (BOARD_XIAO == 1)
      return F("ESP32-C5-XIAO");
      #else
      return F("ESP32-C5");
      #endif
    #elif (CONFIG_IDF_TARGET_ESP32C6)
      //  MCU      TX   RX   SDA  SCL  SS  MOSI MISO SCK
      //  C6       16   17    23   22  18   19   20  21
      //  C6-mini  16   17    20   19   4    5    6   7 (вариант makergo_c6_supermini)
      //  C6-Zero  16   17    14   15  18   19   20  21 (вариант waveshare_esp32_c6_zero)
      //  C6-xiao  16   17    22   23  21   18   20  19 (вариант XIAO_ESP32C6)
      #if (BOARD_ZERO == 1)
      return F("ESP32-C6-ZERO");
      #elif (BOARD_XIAO == 1)
      return F("ESP32-C6-XIAO");
      #else
      if (SCL == 19) return F("ESP32-C6-SUPERMINI");
      return F("ESP32-C6");
      #endif
    #else
      return F("ESP32");
    #endif
  #elif defined(ESP8266)
    #if defined(ESP8266_NODEMCU)
      return F("ESP8266 NodeMCU");
    #elif defined(ESP8266_WEMOS)
      return F("ESP8266 Wemos d1 mini");
    #else
      return F("ESP8266");
    #endif
  #else
    return F("Unknown");
  #endif
}

String humanReadableSize(const size_t bytes) {
  if (bytes < 1024) return String(bytes) + " B";
  else if (bytes < (1024 * 1024)) return String(bytes / 1024.0) + " KB";
  else if (bytes < (1024 * 1024 * 1024)) return String(bytes / 1024.0 / 1024.0) + " MB";
  else return String(bytes / 1024.0 / 1024.0 / 1024.0) + " GB";
}

size_t utf8SafeCut(const String& str, size_t maxLen) {
    size_t cut = min(maxLen, (size_t)str.length());

    while (cut > 0 && cut < str.length() &&
           (((uint8_t)str[cut] & 0xC0) == 0x80)) {
        cut--;
    }

    return cut;
}