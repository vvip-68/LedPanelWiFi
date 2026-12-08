// ============================================================================
//  fx3.h - расширенный набор эффектов для GyverPanelWiFi
// ----------------------------------------------------------------------------
//  Здесь собраны эффекты из коллекции effects.ino (файл лежит рядом с папкой
//  прошивки). Они адаптированы под 2D-матрицу (pWIDTH x pHEIGHT) и подключены
//  к штатному механизму эффектов прошивки:
//    * параметр эффекта #1 (ползунок "Масштаб")  -> modes[].Scale  (0..100)
//    * параметр эффекта #2 (ползунок "Скорость") -> modes[].Speed  (0..255)
//    * контраст/яркость                          -> getBrightnessCalculated()
//  Код портированных эффектов вынесен в fx3_effects.h и обёрнут в namespace
//  fx3 - так имена общих переменных и функций не конфликтуют с уже существующими
//  effects.ino / effects2.ino.
//
//  Чтобы отключить эффекты - поставьте FX3_ENABLE 0 (файл custom.ino).
// ============================================================================

#ifndef FX3_H
#define FX3_H

#ifndef FX3_ENABLE
  #define FX3_ENABLE 1
#endif

#define FX3_FRAME_MIN 10
#define FX3_FRAME_MAX 45

#if (FX3_ENABLE == 1)

// ---------------------------------------------------------------------------
// Габариты матрицы, под которые рассчитаны статические буферы эффектов.
// pWIDTH/pHEIGHT - РЕАЛЬНЫЕ размеры панели на момент выполнения (могут
// уменьшаться в настройках), поэтому буферы берём по максимуму, вычисленному
// из конфигурации матрицы.
// ---------------------------------------------------------------------------

#if (MATRIX_TYPE == 2)
  #define FX3_MAXW  WIDTH
  #define FX3_MAXH  HEIGHT
#else
  #define FX3_MAXW  (WIDTH  * META_MATRIX_WIDTH)
  #define FX3_MAXH  (HEIGHT * META_MATRIX_HEIGHT)
#endif


// --- Совместимость blur2d: FastLED 3.9+ (ESP32) требует XYMap ---
#if defined(FASTLED_VERSION) && (FASTLED_VERSION >= 3009000)
inline void blur2d_compat(CRGB *leds, uint8_t w, uint8_t h, fract8 amount) {
  blur2d(leds, w, h, amount, XYMap::constructRectangularGrid(w, h));
}
#else
inline void blur2d_compat(CRGB *leds, uint8_t w, uint8_t h, fract8 amount) {
  blur2d(leds, w, h, amount);
}
#endif

namespace fx3 {

// ---------------------------------------------------------------------------
// Совместимость с исходным API коллекции эффектов
// ---------------------------------------------------------------------------

struct FX3ModeSettings {
  uint8_t  Scale;   // "Масштаб" - 0..100 (как в исходной прошивке-источнике)
  uint16_t Speed;   // "Скорость" - 0..255
};

FX3ModeSettings fx3_modes[1];

#define modes       fx3_modes
#define currentMode 0U

// ------------------ общий пул переменных исходного модуля ------------------

#define NUM_LAYERSMAX 2
#define trackingOBJECT_MAX_COUNT (24U)                   // влияет на расход ОЗУ
#define enlargedOBJECT_MAX_COUNT (FX3_MAXW)

uint8_t  hue, hue2;              // постепенный сдвиг оттенка / цикличный счётчик
uint8_t  deltaHue, deltaHue2;
uint8_t  step;                   // счётчик кадров или последовательностей
uint8_t  pcnt;                   // счётчик прогресса
uint8_t  deltaValue;
float    speedfactor;
float    emitterX, emitterY;
uint16_t ff_x, ff_y, ff_z;

uint8_t  noise3d[NUM_LAYERSMAX][FX3_MAXW][FX3_MAXH];   // двухслойная маска
uint8_t  line[FX3_MAXW];
uint8_t  shiftHue[FX3_MAXH];
uint8_t  shiftValue[FX3_MAXH];
CRGB     ledsbuff[FX3_MAXW * FX3_MAXH];

// массивы состояния объектов
float    trackingObjectPosX[trackingOBJECT_MAX_COUNT];
float    trackingObjectPosY[trackingOBJECT_MAX_COUNT];
float    trackingObjectSpeedX[trackingOBJECT_MAX_COUNT];
float    trackingObjectSpeedY[trackingOBJECT_MAX_COUNT];
float    trackingObjectShift[trackingOBJECT_MAX_COUNT];
uint8_t  trackingObjectHue[trackingOBJECT_MAX_COUNT];
uint8_t  trackingObjectState[trackingOBJECT_MAX_COUNT];
bool     trackingObjectIsShift[trackingOBJECT_MAX_COUNT];

uint8_t  enlargedObjectNUM;
uint32_t enlargedObjectTime[enlargedOBJECT_MAX_COUNT];

// Общие константы исходного модуля эффектов (в исходнике вычислялись из
// макросов WIDTH/HEIGHT - здесь считаем из реальных размеров панели).
uint8_t CENTER_X_MINOR, CENTER_Y_MINOR, CENTER_X_MAJOR, CENTER_Y_MAJOR;


// выбор функции квадратного корня (в исходнике - быстрый sqrt3)
#define SQRT_VARIANT sqrtf

// Без этих констант исходные эффекты не компилируются: считаем их по факту.
#define DIMSPEED      (254U - 500U / pWIDTH / pHEIGHT)   // шаг затухания для эффекта Lumenjer
#define SPARKLES_NUM  (pWIDTH / 8U)                      // количество искр в эффектах
#define FIXED_SCALE_FOR_Y 4U                             // константа эффекта "Огонь 2021" (менять нельзя)

// ------------------------- палитры -----------------------------------------

// Исходный модуль умеет выбирать палитру ползунком "Масштаб".
// Используем стандартные палитры FastLED (они есть и в 3.x, и в 4.x).
CRGBPalette16 fx3_palette_storage[9];
CRGBPalette16 *palette_arr[9];
CRGBPalette16 *curPalette = NULL;

inline void fx3_paletteInit() {
  if (palette_arr[0] != NULL) {                    // уже инициализированы
    if (curPalette == NULL) curPalette = palette_arr[0];
    return;
  }
  fx3_palette_storage[0] = PartyColors_p;
  fx3_palette_storage[1] = OceanColors_p;
  fx3_palette_storage[2] = LavaColors_p;
  fx3_palette_storage[3] = HeatColors_p;
  fx3_palette_storage[4] = CloudColors_p;
  fx3_palette_storage[5] = ForestColors_p;
  fx3_palette_storage[6] = RainbowColors_p;
  fx3_palette_storage[7] = RainbowStripeColors_p;
  fx3_palette_storage[8] = CRGBPalette16(CRGB::Black, CRGB::White);
  for (uint8_t i = 0; i < 9; i++) palette_arr[i] = &fx3_palette_storage[i];
  curPalette = palette_arr[0];
}

// выбор текущей палитры по значению "Масштаб" (как в исходнике)
inline void setCurrentPalette() {
  fx3_paletteInit();
  if (modes[currentMode].Scale > 100U) modes[currentMode].Scale = 100U;
  curPalette = palette_arr[(uint8_t)(modes[currentMode].Scale / 100.0F * (sizeof(palette_arr) / sizeof(CRGBPalette16 *) - 0.01F))];
}

// Палитры для эффектов огня (в исходнике - отдельный набор из 9 штук).
// Строим из 4 опорных цветов: 16 оттенков FastLED интерполирует сам.
CRGBPalette16 fx3_fire_storage[9];
CRGBPalette16 *firePalettes[9];

inline void fx3_firePaletteInit() {
  if (firePalettes[0] != NULL) return;
  fx3_fire_storage[0] = CRGBPalette16(CRGB::Black, 0x330E00, 0x992900, CRGB::Gold);         // дрова
  fx3_fire_storage[1] = CRGBPalette16(CRGB::Black, 0x660000, 0xCC0000, 0xFF7800);         // обычный огонь
  fx3_fire_storage[2] = CRGBPalette16(CRGB::Black, 0x6B0000, CRGB::FireBrick, 0xFFD400);   // огонь 2
  fx3_fire_storage[3] = CRGBPalette16(CRGB::Black, 0x470E0E, 0xC14244, CRGB::DeepPink);    // литий
  fx3_fire_storage[4] = CRGBPalette16(CRGB::Black, 0x664200, CRGB::Orange, CRGB::Goldenrod); // натрий
  fx3_fire_storage[5] = CRGBPalette16(CRGB::Black, 0x003300, CRGB::Green, CRGB::LimeGreen);  // медь
  fx3_fire_storage[6] = CRGBPalette16(CRGB::Black, 0x000066, CRGB::Blue, CRGB::LightSkyBlue); // спирт
  fx3_fire_storage[7] = CRGBPalette16(CRGB::Black, 0x1E0034, CRGB::Indigo, CRGB::DarkBlue);   // рубидий
  fx3_fire_storage[8] = CRGBPalette16(CRGB::Black, 0x2D004E, CRGB::MediumPurple, CRGB::DeepPink); // калий
  for (uint8_t i = 0; i < 9; i++) firePalettes[i] = &fx3_fire_storage[i];
}

// пересчёт "центров" матрицы (нужны эффектам Огонь 2018 / Магма и др.)
inline void fx3_updateCenters() {
  CENTER_X_MINOR = (pWIDTH / 2) - ((pWIDTH - 1) & 0x01);
  CENTER_Y_MINOR = (pHEIGHT / 2) - ((pHEIGHT - 1) & 0x01);
  CENTER_X_MAJOR = pWIDTH / 2 + (pWIDTH % 2);
  CENTER_Y_MAJOR = pHEIGHT / 2 + (pHEIGHT % 2);
}

// ---------------------------------------------------------------------------
// Портированные эффекты
// ---------------------------------------------------------------------------


// Сглаженная отрисовка точки (из коллекции effects.ino): в этой прошивке её нет
inline void drawPixelXYF(float x, float y, CRGB color) {
  uint8_t xx = (x - (int)x) * 255, yy = (y - (int)y) * 255, ix = 255 - xx, iy = 255 - yy;
  #define WU_WEIGHT(a,b) ((uint8_t) (((a)*(b)+(a)+(b))>>8))
  uint8_t wu[4] = {WU_WEIGHT(ix, iy), WU_WEIGHT(xx, iy), WU_WEIGHT(ix, yy), WU_WEIGHT(xx, yy)};
  for (uint8_t i = 0; i < 4; i++) {
    int16_t xn = x + (i & 1), yn = y + ((i >> 1) & 1);
    CRGB clr = getPixColorXY(xn, yn);
    clr.r = qadd8(clr.r, (color.r * wu[i]) >> 8);
    clr.g = qadd8(clr.g, (color.g * wu[i]) >> 8);
    clr.b = qadd8(clr.b, (color.b * wu[i]) >> 8);
    drawPixelXY(xn, yn, clr);
  }
  #undef WU_WEIGHT
}

#include "fx3_effects.h"

#undef modes
#undef currentMode

// ---------------------------------------------------------------------------
// Общие функции для эффектов (аналог исходного "общего пула")
// ---------------------------------------------------------------------------


// подготовка кадра: параметры эффекта -> переменные исходного API
inline void fx3_prepareFrame(uint8_t aMode) {
  fx3_modes[0].Scale = (uint8_t)map8(getEffectScaleParamValue(aMode), 0, 100);
  // В прошивке "скорость эффекта" - это интервал кадра (больше = медленнее),
  // а в исходной коллекции Speed - это "быстрее". Поэтому инвертируем.
  fx3_modes[0].Speed = 255 - getEffectSpeedValue(aMode);
  if (fx3_modes[0].Speed == 0) fx3_modes[0].Speed = 1;
}

// Проверка габаритов: эффекты используют статические буферы под максимальный
// размер панели. Если в настройках выставили матрицу больше - эффект не рисуем.
inline bool fx3_geometryOk() {
  return (pWIDTH <= FX3_MAXW) && (pHEIGHT <= FX3_MAXH) && (pWIDTH > 1) && (pHEIGHT > 1);
}

// ---------------------------------------------------------------------------
// Диспетчер эффектов
// ---------------------------------------------------------------------------

inline void fx3_processEffect(uint8_t aMode) {
  if (!fx3_geometryOk()) return;
  fx3_prepareFrame(aMode);
  fx3_paletteInit();
  fx3_firePaletteInit();
  fx3_updateCenters();

  switch (aMode) {

    case MC_FX_STORM:        stormRoutine2();      break;
    case MC_FX_COMET:        ColorCometRoutine();  break;
    case MC_FX_BBALLS:       BBallsRoutine();      break;
    case MC_FX_SPIRO:        spiroRoutine();       break;
    case MC_FX_RAIN:         RainRoutine();        break;
    case MC_FX_WHIRL:        whirlRoutine(false);  break;
    case MC_FX_WAVE:         WaveRoutine();        break;
    case MC_FX_FIRE2018:     Fire2018_2();         break;
    case MC_FX_BOUNCE:       bounceRoutine();      break;
    case MC_FX_LAVALAMP:     LavaLampRoutine();    break;
    case MC_FX_DNA:          DNARoutine();         break;
    case MC_FX_OSCILLATOR:   oscillatingRoutine(); break;
    case MC_FX_FIRE2020:     fire2020Routine2();   break;
    case MC_FX_ATTRACT:      attractRoutine();     break;
    case MC_FX_SMOKE:        smokeballsRoutine();  break;
    case MC_FX_NEXUS:        nexusRoutine();       break;
    case MC_FX_STARFIELD:    starfield2Routine();  break;
    case MC_FX_SAND:         sandRoutine();        break;
    case MC_FX_MAGMA:        magmaRoutine();       break;
    case MC_FX_FIRE2021:     Fire2021Routine();    break;

    default: break;
  }
}

}  // namespace fx3

#endif  // FX3_ENABLE
#endif  // FX3_H
