// ---------------------------------------------------------------------------
// ВНИМАНИЕ: файл сгенерирован скриптом _port_tools/build_fx3.py
// Портированные эффекты из effects.ino (исходный файл лежит рядом с папкой прошивки).
// Подключается из fx3.h. Правки API (pWIDTH/pHEIGHT) внесены автоматически.
// ---------------------------------------------------------------------------

// ================= fx3 raw: boids =================
template <class T>
class Vector2 {
public:
    T x, y;

    Vector2() :x(0), y(0) {}
    Vector2(T x, T y) : x(x), y(y) {}
    Vector2(const Vector2& v) : x(v.x), y(v.y) {}

    Vector2& operator=(const Vector2& v) {
        x = v.x;
        y = v.y;
        return *this;
    }
    
    bool isEmpty() {
        return x == 0 && y == 0;
    }

    bool operator==(Vector2& v) {
        return x == v.x && y == v.y;
    }

    bool operator!=(Vector2& v) {
        return !(x == y);
    }

    Vector2 operator+(Vector2& v) {
        return Vector2(x + v.x, y + v.y);
    }
    Vector2 operator-(Vector2& v) {
        return Vector2(x - v.x, y - v.y);
    }

    Vector2& operator+=(Vector2& v) {
        x += v.x;
        y += v.y;
        return *this;
    }
    Vector2& operator-=(Vector2& v) {
        x -= v.x;
        y -= v.y;
        return *this;
    }

    Vector2 operator+(double s) {
        return Vector2(x + s, y + s);
    }
    Vector2 operator-(double s) {
        return Vector2(x - s, y - s);
    }
    Vector2 operator*(double s) {
        return Vector2(x * s, y * s);
    }
    Vector2 operator/(double s) {
        return Vector2(x / s, y / s);
    }
    
    Vector2& operator+=(double s) {
        x += s;
        y += s;
        return *this;
    }
    Vector2& operator-=(double s) {
        x -= s;
        y -= s;
        return *this;
    }
    Vector2& operator*=(double s) {
        x *= s;
        y *= s;
        return *this;
    }
    Vector2& operator/=(double s) {
        x /= s;
        y /= s;
        return *this;
    }

    void set(T x, T y) {
        this->x = x;
        this->y = y;
    }

    void rotate(double deg) {
        double theta = deg / 180.0 * M_PI;
        double c = cos(theta);
        double s = sin(theta);
        double tx = x * c - y * s;
        double ty = x * s + y * c;
        x = tx;
        y = ty;
    }

    Vector2& normalize() {
        if (length() == 0) return *this;
        *this *= (1.0 / length());
        return *this;
    }

    float dist(Vector2 v) const {
        Vector2 d(v.x - x, v.y - y);
        return d.length();
    }
    float length() const {
        //return SQRT_VARIANT(x * x + y * y); некорректно работает через sqrt3, нужно sqrt
        return sqrt(x * x + y * y);
    }

    float mag() const {
        return length();
    }

    float magSq() {
        return (x * x + y * y);
    }

    void truncate(double length) {
        double angle = atan2f(y, x);
        x = length * cos(angle);
        y = length * sin(angle);
    }

    Vector2 ortho() const {
        return Vector2(y, -x);
    }

    static float dot(Vector2 v1, Vector2 v2) {
        return v1.x * v2.x + v1.y * v2.y;
    }
    static float cross(Vector2 v1, Vector2 v2) {
        return (v1.x * v2.y) - (v1.y * v2.x);
    }

    void limit(float max) {
        if (magSq() > max*max) {
            normalize();
            *this *= max;
        }
    }
};

typedef Vector2<float> PVector;

// Flocking
// Daniel Shiffman <http://www.shiffman.net>
// The Nature of Code, Spring 2009

// Boid class
// Methods for Separation, Cohesion, Alignment added

class Boid {
  public:

    PVector location;
    PVector velocity;
    PVector acceleration;
    float maxforce;    // Maximum steering force
    float maxspeed;    // Maximum speed

    float desiredseparation = 4;
    float neighbordist = 8;
    byte colorIndex = 0;
    float mass;

    boolean enabled = true;

    Boid() {}

    Boid(float x, float y) {
      acceleration = PVector(0, 0);
      velocity = PVector(randomf(), randomf());
      location = PVector(x, y);
      maxspeed = 1.5;
      maxforce = 0.05;
    }

    static float randomf() {
      return mapfloat(random(0, 255), 0, 255, -.5, .5);
    }

    static float mapfloat(float x, float in_min, float in_max, float out_min, float out_max) {
      return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
    }

    void run(Boid boids [], uint8_t boidCount) {
      flock(boids, boidCount);
      update();
      // wrapAroundBorders();
      // render();
    }

    // Method to update location
    void update() {
      // Update velocity
      velocity += acceleration;
      // Limit speed
      velocity.limit(maxspeed);
      location += velocity;
      // Reset acceleration to 0 each cycle
      acceleration *= 0;
    }

    void applyForce(PVector force) {
      // We could add mass here if we want A = F / M
      acceleration += force;
    }

    void repelForce(PVector obstacle, float radius) {
      //Force that drives boid away from obstacle.

      PVector futPos = location + velocity; //Calculate future position for more effective behavior.
      PVector dist = obstacle - futPos;
      float d = dist.mag();

      if (d <= radius) {
        PVector repelVec = location - obstacle;
        repelVec.normalize();
        if (d != 0) { //Don't divide by zero.
          // float scale = 1.0 / d; //The closer to the obstacle, the stronger the force.
          repelVec.normalize();
          repelVec *= (maxforce * 7);
          if (repelVec.mag() < 0) { //Don't let the boids turn around to avoid the obstacle.
            repelVec.y = 0;
          }
        }
        applyForce(repelVec);
      }
    }

    // We accumulate a new acceleration each time based on three rules
    void flock(Boid boids [], uint8_t boidCount) {
      PVector sep = separate(boids, boidCount);   // Separation
      PVector ali = align(boids, boidCount);      // Alignment
      PVector coh = cohesion(boids, boidCount);   // Cohesion
      // Arbitrarily weight these forces
      sep *= 1.5;
      ali *= 1.0;
      coh *= 1.0;
      // Add the force vectors to acceleration
      applyForce(sep);
      applyForce(ali);
      applyForce(coh);
    }

    // Separation
    // Method checks for nearby boids and steers away
    PVector separate(Boid boids [], uint8_t boidCount) {
      PVector steer = PVector(0, 0);
      int count = 0;
      // For every boid in the system, check if it's too close
      for (int i = 0; i < boidCount; i++) {
        Boid other = boids[i];
        if (!other.enabled)
          continue;
        float d = location.dist(other.location);
        // If the distance is greater than 0 and less than an arbitrary amount (0 when you are yourself)
        if ((d > 0) && (d < desiredseparation)) {
          // Calculate vector pointing away from neighbor
          PVector diff = location - other.location;
          diff.normalize();
          diff /= d;        // Weight by distance
          steer += diff;
          count++;            // Keep track of how many
        }
      }
      // Average -- divide by how many
      if (count > 0) {
        steer /= (float) count;
      }

      // As long as the vector is greater than 0
      if (steer.mag() > 0) {
        // Implement Reynolds: Steering = Desired - Velocity
        steer.normalize();
        steer *= maxspeed;
        steer -= velocity;
        steer.limit(maxforce);
      }
      return steer;
    }

    // Alignment
    // For every nearby boid in the system, calculate the average velocity
    PVector align(Boid boids [], uint8_t boidCount) {
      PVector sum = PVector(0, 0);
      int count = 0;
      for (int i = 0; i < boidCount; i++) {
        Boid other = boids[i];
        if (!other.enabled)
          continue;
        float d = location.dist(other.location);
        if ((d > 0) && (d < neighbordist)) {
          sum += other.velocity;
          count++;
        }
      }
      if (count > 0) {
        sum /= (float) count;
        sum.normalize();
        sum *= maxspeed;
        PVector steer = sum - velocity;
        steer.limit(maxforce);
        return steer;
      }
      else {
        return PVector(0, 0);
      }
    }

    // Cohesion
    // For the average location (i.e. center) of all nearby boids, calculate steering vector towards that location
    PVector cohesion(Boid boids [], uint8_t boidCount) {
      PVector sum = PVector(0, 0);   // Start with empty vector to accumulate all locations
      int count = 0;
      for (int i = 0; i < boidCount; i++) {
        Boid other = boids[i];
        if (!other.enabled)
          continue;
        float d = location.dist(other.location);
        if ((d > 0) && (d < neighbordist)) {
          sum += other.location; // Add location
          count++;
        }
      }
      if (count > 0) {
        sum /= count;
        return seek(sum);  // Steer towards the location
      }
      else {
        return PVector(0, 0);
      }
    }

    // A method that calculates and applies a steering force towards a target
    // STEER = DESIRED MINUS VELOCITY
    PVector seek(PVector target) {
      PVector desired = target - location;  // A vector pointing from the location to the target
      // Normalize desired and scale to maximum speed
      desired.normalize();
      desired *= maxspeed;
      // Steering = Desired minus Velocity
      PVector steer = desired - velocity;
      steer.limit(maxforce);  // Limit to maximum steering force
      return steer;
    }

    // A method that calculates a steering force towards a target
    // STEER = DESIRED MINUS VELOCITY
    void arrive(PVector target) {
      PVector desired = target - location;  // A vector pointing from the location to the target
      float d = desired.mag();
      // Normalize desired and scale with arbitrary damping within 100 pixels
      desired.normalize();
      if (d < 4) {
        float m = map(d, 0, 100, 0, maxspeed);
        desired *= m;
      }
      else {
        desired *= maxspeed;
      }

      // Steering = Desired minus Velocity
      PVector steer = desired - velocity;
      steer.limit(maxforce);  // Limit to maximum steering force
      applyForce(steer);
      //Serial.println(d);
    }

    void wrapAroundBorders() {
      if (location.x < 0) location.x = pWIDTH - 1;
      if (location.y < 0) location.y = pHEIGHT - 1;
      if (location.x >= pWIDTH) location.x = 0;
      if (location.y >= pHEIGHT) location.y = 0;
    }

    void avoidBorders() {
      PVector desired = velocity;

      if (location.x < 8) desired = PVector(maxspeed, velocity.y);
      if (location.x >= pWIDTH - 8) desired = PVector(-maxspeed, velocity.y);
      if (location.y < 8) desired = PVector(velocity.x, maxspeed);
      if (location.y >= pHEIGHT - 8) desired = PVector(velocity.x, -maxspeed);

      if (desired != velocity) {
        PVector steer = desired - velocity;
        steer.limit(maxforce);
        applyForce(steer);
      }

      if (location.x < 0) location.x = 0;
      if (location.y < 0) location.y = 0;
      if (location.x >= pWIDTH) location.x = pWIDTH - 1;
      if (location.y >= pHEIGHT) location.y = pHEIGHT - 1;
    }

    bool bounceOffBorders(float bounce) {
      bool bounced = false;

      if (location.x >= pWIDTH) {
        location.x = pWIDTH - 1;
        velocity.x *= -bounce;
        bounced = true;
      }
      else if (location.x < 0) {
        location.x = 0;
        velocity.x *= -bounce;
        bounced = true;
      }

      if (location.y >= pHEIGHT) {
        location.y = pHEIGHT - 1;
        velocity.y *= -bounce;
        bounced = true;
      }
      else if (location.y < 0) {
        location.y = 0;
        velocity.y *= -bounce;
        bounced = true;
      }

      return bounced;
    }

    void render() {
      // // Draw a triangle rotated in the direction of velocity
      // float theta = velocity.heading2D() + radians(90);
      // fill(175);
      // stroke(0);
      // pushMatrix();
      // translate(location.x,location.y);
      // rotate(theta);
      // beginShape(TRIANGLES);
      // vertex(0, -r*2);
      // vertex(-r, r*2);
      // vertex(r, r*2);
      // endShape();
      // popMatrix();
      // backgroundLayer.drawPixel(location.x, location.y, CRGB::Blue);
    }
};

static const uint8_t AVAILABLE_BOID_COUNT = 20U;
Boid boids[AVAILABLE_BOID_COUNT]; 

static const uint8_t boidCount = 10;
Boid predator;
PVector wind;
bool predatorPresent = true;

// ================= fx3: blurScreen =================
// стандартные функции библиотеки LEDraw от @Palpalych (для адаптаций его эффектов)
void blurScreen(fract8 blur_amount, CRGB *LEDarray = leds)
{
  blur2d_compat(LEDarray, pWIDTH, pHEIGHT, blur_amount);
}

// ================= fx3: dimAll =================

void dimAll(uint8_t value, CRGB *LEDarray = leds) {
  //for (uint16_t i = 0; i < NUM_LEDS; i++) {
  //  leds[i].nscale8(value); //fadeToBlackBy
  //}
  // теперь короткий вариант
  nscale8(LEDarray, NUM_LEDS, value);
  //fadeToBlackBy(LEDarray, NUM_LEDS, 255U - value); // эквивалент  
}

// ================= fx3: fmap =================

//---------- Эффект "Фейерверк" Салют ---
//адаптация и переписал - kostyamat
//https://gist.github.com/jasoncoon/0cccc5ba7ab108c0a373
//https://github.com/marcmerlin/FastLED_NeoMatrix_SmartMatrix_LEDMatrix_GFX_Demos/blob/master/FastLED/FireWorks2/FireWorks2.ino

// не понравился
/*
#define MODEL_BORDER (pHEIGHT - 4U)  // как далеко за экран может вылетить снаряд, если снаряд вылетает за экран, то всышка белого света (не особо логично)
#define MODEL_WIDTH  (MODEL_BORDER + pWIDTH  + MODEL_BORDER) // не трогать, - матиматика
#define MODEL_HEIGHT (MODEL_BORDER + pHEIGHT + MODEL_BORDER) // -//-
#define PIXEL_X_OFFSET ((MODEL_WIDTH  - pWIDTH ) / 2) // -//-
#define PIXEL_Y_OFFSET ((MODEL_HEIGHT - pHEIGHT) / 2) // -//-

#define SPARK 8U // максимальное количество снарядов
#define NUM_SPARKS pWIDTH // количество разлетающихся петард (частей снаряда)
const saccum78 gGravity = 10;
const fract8  gBounce = 127;
const fract8  gDrag = 255;

typedef struct _DOTS_STORE {
    accum88 gBurstx;
    accum88 gBursty;
    saccum78 gBurstxv;
    saccum78 gBurstyv;
    CRGB gBurstcolor;
    bool gSkyburst = false;
} DOTS_STORE;
DOTS_STORE store[SPARK];

class Dot {    // класс для создания снарядов и питард
public:
  byte    show;
  byte    theType;
  accum88 x;
  accum88 y;
  saccum78 xv;
  saccum78 yv;
  accum88 r;
  CRGB color;

  Dot() {
    show = 0;
    theType = 0;
    x =  0;
    y =  0;
    xv = 0;
    yv = 0;
    r  = 0;
    color.setRGB( 0, 0, 0);
  }

  void Draw()
  {
    if( !show) return;
    byte ix, xe, xc;
    byte iy, ye, yc;
    screenscale( x, MODEL_WIDTH, ix, xe);
    screenscale( y, MODEL_HEIGHT, iy, ye);
    yc = 255 - ye;
    xc = 255 - xe;
    
    CRGB c00 = CRGB( dim8_video( scale8( scale8( color.r, yc), xc)), 
                     dim8_video( scale8( scale8( color.g, yc), xc)), 
                     dim8_video( scale8( scale8( color.b, yc), xc))
                     );
    CRGB c01 = CRGB( dim8_video( scale8( scale8( color.r, ye), xc)), 
                     dim8_video( scale8( scale8( color.g, ye), xc)), 
                     dim8_video( scale8( scale8( color.b, ye), xc))
                     );

    CRGB c10 = CRGB( dim8_video( scale8( scale8( color.r, yc), xe)), 
                     dim8_video( scale8( scale8( color.g, yc), xe)), 
                     dim8_video( scale8( scale8( color.b, yc), xe))
                     );
    CRGB c11 = CRGB( dim8_video( scale8( scale8( color.r, ye), xe)), 
                     dim8_video( scale8( scale8( color.g, ye), xe)), 
                     dim8_video( scale8( scale8( color.b, ye), xe))
                     );

    piXY(ix, iy) += c00;
    piXY(ix, iy + 1) += c01;
    piXY(ix + 1, iy) += c10;
    piXY(ix + 1, iy + 1) += c11;
  }
  
  void Move(byte num, bool Flashing)
  {
    if( !show) return;
    yv -= gGravity;
    xv = scale15by8_local( xv, gDrag);    
    yv = scale15by8_local( yv, gDrag);

    if( theType == 2) {
      xv = scale15by8_local( xv, gDrag);    
      yv = scale15by8_local( yv, gDrag);
      color.nscale8( 255);
      if( !color) {
        show = 0;
      }
    }
    // if we'd hit the ground, bounce
    if( yv < 0 && (y < (-yv)) ) {
      if( theType == 2 ) {
        show = 0;
      } else {
        yv = -yv;
        yv = scale15by8_local( yv, gBounce);
        if( yv < 500 ) {
          show = 0;
        }
      }
    }   
    if (yv < -300) { // && (!(oyv < 0)) ) {
      // pinnacle
      if( theType == 1 ) {

        if( (y > (uint16_t)(0x8000)) && (random8() < 32) && Flashing) {
          // boom
          LEDS.showColor( CRGB::Gray);
          LEDS.showColor( CRGB::Black);
        }

        show = 0;

        store[num].gSkyburst = true;
        store[num].gBurstx = x;
        store[num].gBursty = y;
        store[num].gBurstxv = xv;
        store[num].gBurstyv = yv;
        store[num].gBurstcolor = CRGB(random8(), random8(), random8());        
      }
    }
    if( theType == 2) {
      if( ((xv >  0) && (x > xv)) ||
          ((xv < 0 ) && (x < (0xFFFF + xv))) )  {
        x += xv;
      } else {
        show = 0;
      }
    } else {
      x += xv;
    }
    y += yv;
    
  }
  
  void GroundLaunch()
  {
    yv = 600 + random16(400 + (25 * pHEIGHT));
    if(yv > 1200) yv = 1200;
    xv = (int16_t)random16(600) - (int16_t)300;
    y = 0;
    x = 0x8000; 
    color = CHSV(0, 0, 130); // цвет запускаемого снаряда
    show = 1;
  }
  
  void Skyburst( accum88 basex, accum88 basey, saccum78 basedv, CRGB& basecolor, uint8_t dim)
  {
    yv = (int16_t)0 + (int16_t)random16(1500) - (int16_t)500;
    xv = basedv + (int16_t)random16(2000) - (int16_t)1000;
    y = basey;
    x = basex;
    color = basecolor;
    //EffectMath::makeBrighter(color, 50);
    color *= dim; //50;
    theType = 2;
    show = 1;
  }
  
//  CRGB &piXY(byte x, byte y);

  int16_t scale15by8_local( int16_t i, fract8 _scale )
  {
    int16_t result;
    result = (int32_t)((int32_t)i * _scale) / 256;
    return result;
  };

  void screenscale(accum88 a, byte N, byte &screen, byte &screenerr)
  {
    byte ia = a >> 8;
    screen = scale8(ia, N);
    byte m = screen * (256 / N);
    screenerr = (ia - m) * scale8(255, N);
    return;
  };
};


uint16_t launchcountdown[SPARK];
//bool flashing = true; // нахрен эти вспышки прямо в коде false напишу
Dot gDot[SPARK];
Dot gSparks[NUM_SPARKS];

CRGB overrun;
CRGB& piXY(byte x, byte y) {
  x -= PIXEL_X_OFFSET;
  //x = (x - PIXEL_X_OFFSET) % pWIDTH; // зацикливаем поле по иксу
  y -= PIXEL_Y_OFFSET;
  if( x < pWIDTH && y < pHEIGHT) {
    return leds[XY(x, y)];
  } else
    //return empty; // fixed //  CRGB empty = CRGB(0,0,0);
    return overrun;//CRGB(0,0,0);
}


void sparkGen() {
  for (byte c = 0; c < enlargedObjectNUM; c++) { // modes[currentMode].Scale / хз
    if( gDot[c].show == 0 ) {
      if( launchcountdown[c] == 0) {
        gDot[c].GroundLaunch();
        gDot[c].theType = 1;
        launchcountdown[c] = random16(1200 - modes[currentMode].Speed*4) + 1;
      } else {
        launchcountdown[c] --;
      }
    }
   if( store[c].gSkyburst) {
     store[c].gBurstcolor = CHSV(random8(), 200, 100);
     store[c].gSkyburst = false;
     byte nsparks = random8( NUM_SPARKS / 2, NUM_SPARKS + 1);
     for( byte b = 0; b < nsparks; b++) {
       gSparks[b].Skyburst( store[c].gBurstx, store[c].gBursty, store[c].gBurstyv, store[c].gBurstcolor, pcnt);
     }
   }
    
  }
  
  //myLamp.blur2d(20);
}

void fireworksRoutine()
{
  if (loadingFlag)
  {
    loadingFlag = false;
    enlargedObjectNUM = (modes[currentMode].Scale - 1U) / 99.0 * (SPARK - 1U) + 1U;
    if (enlargedObjectNUM > SPARK) enlargedObjectNUM = SPARK;
    
    for (byte c = 0; c < SPARK; c++)
      launchcountdown[c] = 0;
  }

  //random16_add_entropy(analogRead(A0));
  pcnt = beatsin8(100, 20, 100);
  if (hue++ % 10 == 0U){//  EVERY_N_MILLIS(EFFECTS_RUN_TIMER * 10) {
    deltaValue = random8(25, 50);
  }
//  EVERY_N_MILLIS(10) {//странный интервал
    fadeToBlackBy(leds, NUM_LEDS, deltaValue);
    sparkGen();
    //memset8( leds, 0, NUM_LEDS * 3);
  
    for (byte a = 0; a < enlargedObjectNUM; a++) { //modes[currentMode].Scale / хз
      gDot[a].Move(a, false);//flashing);
      gDot[a].Draw();
    }
    for( byte b = 0; b < NUM_SPARKS; b++) {
      gSparks[b].Move(0, false);//flashing);
      gSparks[b].Draw();
    }
//  }
}
*/ 

// ----------------------------- Жидкая лампа ---------------------
// ----------- Эффект "Лавовая лампа" (c) obliterator
// https://github.com/DmytroKorniienko/FireLamp_JeeUI/commit/9bad25adc2c917fbf3dfa97f4c498769aaf76ebe
// с генератором палитр by SottNick


//аналог ардуино функции map(), но только для float
float fmap(const float x, const float in_min, const float in_max, const float out_min, const float out_max){
        return (out_max - out_min) * (x - in_min) / (in_max - in_min) + out_min;
    }

// ================= fx3: drawPixelXYFseamless =================

// ============= Эффект Реакция Белоусова-Жаботинского (Осциллятор) ===============
// по наводке https://www.wikiwand.com/ru/%D0%9A%D0%BB%D0%B5%D1%82%D0%BE%D1%87%D0%BD%D1%8B%D0%B9_%D0%B0%D0%B2%D1%82%D0%BE%D0%BC%D0%B0%D1%82
// (c) SottNick

void drawPixelXYFseamless(float x, float y, CRGB color)
{
  uint8_t xx = (x - (int)x) * 255, yy = (y - (int)y) * 255, ix = 255 - xx, iy = 255 - yy;
  // calculate the intensities for each affected pixel
  #define WU_WEIGHT(a,b) ((uint8_t) (((a)*(b)+(a)+(b))>>8))
  uint8_t wu[4] = {WU_WEIGHT(ix, iy), WU_WEIGHT(xx, iy),
                   WU_WEIGHT(ix, yy), WU_WEIGHT(xx, yy)};
  // multiply the intensities by the colour, and saturating-add them to the pixels
  for (uint8_t i = 0; i < 4; i++) {
    uint8_t xn = (int8_t)(x + (i & 1)) % pWIDTH;
    uint8_t yn = (int8_t)(y + ((i >> 1) & 1)) % pHEIGHT;
    CRGB clr = getPixColorXY(xn, yn);
    clr.r = qadd8(clr.r, (color.r * wu[i]) >> 8);
    clr.g = qadd8(clr.g, (color.g * wu[i]) >> 8);
    clr.b = qadd8(clr.b, (color.b * wu[i]) >> 8);
    drawPixelXY(xn, yn, clr);
  }
}

// ================= fx3: calcNeighbours =================
/*
class oscillatingCell {
public:
  byte red; // значения 0 или 1
  byte blue; // значения 0 или 1
  byte green; // значения 0 или 1
  byte color; // значения от 0 до 2
};
oscillatingCell oscillatingWorld[pWIDTH][pHEIGHT];

будем использовать вместо них всех имеющийся в прошивке массив
uint8_t noise3d[2][pWIDTH][pHEIGHT]; 
*/

uint8_t calcNeighbours(uint8_t x, uint8_t y, uint8_t n) {
  return (noise3d[0][(x + 1) % pWIDTH][y] == n) +
         (noise3d[0][x][(y + 1) % pHEIGHT] == n) +
         (noise3d[0][(x + pWIDTH - 1) % pWIDTH][y] == n) +
         (noise3d[0][x][(y + pHEIGHT - 1) % pHEIGHT] == n) +
         (noise3d[0][(x + 1) % pWIDTH][(y + 1) % pHEIGHT] == n) +
         (noise3d[0][(x + pWIDTH - 1) % pWIDTH][(y + 1) % pHEIGHT] == n) +
         (noise3d[0][(x + pWIDTH - 1) % pWIDTH][(y + pHEIGHT - 1) % pHEIGHT] == n) +
         (noise3d[0][(x + 1) % pWIDTH][(y + pHEIGHT - 1) % pHEIGHT] == n);
    }

// ================= fx3: eNs_setup =================

// --------------------------- эффект кометы ----------------------

// далее идут общие процедуры для эффектов от Stefan Petrick, а непосредственно Комета - в самом низу
//const uint8_t CENTER_X_MINOR =  (pWIDTH / 2) -  ((pWIDTH - 1) & 0x01);
//const uint8_t CENTER_Y_MINOR = (pHEIGHT / 2) - ((pHEIGHT - 1) & 0x01);
int8_t zD;
int8_t zF;
// The coordinates for 3 16-bit noise spaces.
#define NUM_LAYERS 1 // в кометах используется 1 слой, но для огня 2018 нужно 2

uint32_t noise32_x[NUM_LAYERSMAX];
uint32_t noise32_y[NUM_LAYERSMAX];
uint32_t noise32_z[NUM_LAYERSMAX];
uint32_t scale32_x[NUM_LAYERSMAX];
uint32_t scale32_y[NUM_LAYERSMAX];

uint8_t noisesmooth;
bool eNs_isSetupped;

void eNs_setup() {
  noisesmooth = 200;
  for (uint8_t i = 0; i < NUM_LAYERS; i++) {
    noise32_x[i] = random16();
    noise32_y[i] = random16();
    noise32_z[i] = random16();
    scale32_x[i] = 6000;
    scale32_y[i] = 6000;
  }
  eNs_isSetupped = true;
}

// ================= fx3: FillNoise =================

void FillNoise(int8_t layer) {
  for (uint8_t i = 0; i < pWIDTH; i++) {
    int32_t ioffset = scale32_x[layer] * (i - CENTER_X_MINOR);
    for (uint8_t j = 0; j < pHEIGHT; j++) {
      int32_t joffset = scale32_y[layer] * (j - CENTER_Y_MINOR);
      int8_t data = inoise16(noise32_x[layer] + ioffset, noise32_y[layer] + joffset, noise32_z[layer]) >> 8;
      int8_t olddata = noise3d[layer][i][j];
      int8_t newdata = scale8( olddata, noisesmooth ) + scale8( data, 255 - noisesmooth );
      data = newdata;
      noise3d[layer][i][j] = data;
    }
  }
}

// ================= fx3: MoveFractionalNoiseX =================
/* эти функции в данных эффектах не используются, но на всякий случай уже адаптированы
void MoveX(int8_t delta) {
  //CLS2();
  for (uint8_t y = 0; y < pHEIGHT; y++) {
    for (uint8_t x = 0; x < pWIDTH - delta; x++) {
      ledsbuff[XY(x, y)] = leds[XY(x + delta, y)];
    }
    for (uint8_t x = pWIDTH - delta; x < pWIDTH; x++) {
      ledsbuff[XY(x, y)] = leds[XY(x + delta - pWIDTH, y)];
    }
  }
  //CLS();
  // write back to leds
  memcpy((void *)leds, (const void *)ledsbuff, sizeof(CRGB)* NUM_LEDS);
  //какого хера тут было поштучное копирование - я хз
  //for (uint8_t y = 0; y < pHEIGHT; y++) {
  //  for (uint8_t x = 0; x < pWIDTH; x++) {
  //    leds[XY(x, y)] = ledsbuff[XY(x, y)];
  //  }
  //}
}

void MoveY(int8_t delta) {
  //CLS2();
  for (uint8_t x = 0; x < pWIDTH; x++) {
    for (uint8_t y = 0; y < pHEIGHT - delta; y++) {
      ledsbuff[XY(x, y)] = leds[XY(x, y + delta)];
    }
    for (uint8_t y = pHEIGHT - delta; y < pHEIGHT; y++) {
      ledsbuff[XY(x, y)] = leds[XY(x, y + delta - pHEIGHT)];
    }
  }
  //CLS();
  // write back to leds
  memcpy((void *)leds, (const void *)ledsbuff, sizeof(CRGB)* NUM_LEDS);
  //какого хера тут было поштучное копирование - я хз
  //for (uint8_t y = 0; y < pHEIGHT; y++) {
  //  for (uint8_t x = 0; x < pWIDTH; x++) {
  //    leds[XY(x, y)] = ledsbuff[XY(x, y)];
  //  }
  //}
}
*/

void MoveFractionalNoiseX(int8_t amplitude = 1, float shift = 0) {
  for (uint8_t y = 0; y < pHEIGHT; y++) {
    int16_t amount = ((int16_t)noise3d[0][0][y] - 128) * 2 * amplitude + shift * 256  ;
    int8_t delta = abs(amount) >> 8 ;
    int8_t fraction = abs(amount) & 255;
    for (uint8_t x = 0 ; x < pWIDTH; x++) {
      if (amount < 0) {
        zD = x - delta; zF = zD - 1;
      } else {
        zD = x + delta; zF = zD + 1;
      }
      CRGB PixelA = CRGB::Black  ;
      if ((zD >= 0) && (zD < pWIDTH)) PixelA = leds[XY(zD, y)];
      CRGB PixelB = CRGB::Black ;
      if ((zF >= 0) && (zF < pWIDTH)) PixelB = leds[XY(zF, y)];
      ledsbuff[XY(x, y)] = (PixelA.nscale8(ease8InOutApprox(255 - fraction))) + (PixelB.nscale8(ease8InOutApprox(fraction)));   // lerp8by8(PixelA, PixelB, fraction );
    }
  }
  memcpy((void *)leds, (const void *)ledsbuff, sizeof(CRGB)* NUM_LEDS);
}

// ================= fx3: MoveFractionalNoiseY =================

void MoveFractionalNoiseY(int8_t amplitude = 1, float shift = 0) {
  for (uint8_t x = 0; x < pWIDTH; x++) {
    int16_t amount = ((int16_t)noise3d[0][x][0] - 128) * 2 * amplitude + shift * 256 ;
    int8_t delta = abs(amount) >> 8 ;
    int8_t fraction = abs(amount) & 255;
    for (uint8_t y = 0 ; y < pHEIGHT; y++) {
      if (amount < 0) {
        zD = y - delta; zF = zD - 1;
      } else {
        zD = y + delta; zF = zD + 1;
      }
      CRGB PixelA = CRGB::Black ;
      if ((zD >= 0) && (zD < pHEIGHT)) PixelA = leds[XY(x, zD)];
      CRGB PixelB = CRGB::Black ;
      if ((zF >= 0) && (zF < pHEIGHT)) PixelB = leds[XY(x, zF)];
      ledsbuff[XY(x, y)] = (PixelA.nscale8(ease8InOutApprox(255 - fraction))) + (PixelB.nscale8(ease8InOutApprox(fraction)));
    }
  }
  memcpy((void *)leds, (const void *)ledsbuff, sizeof(CRGB)* NUM_LEDS);
}

// ================= fx3: stormRoutine2 =================


// ------------- метель - 2 -------------
//SNOWSTORM / МЕТЕЛЬ # STARFALL / ЗВЕЗДОПАД ***** V1.2
// v1.0 - Updating for GuverLamp v1.7 by PalPalych 12.03.2020
// v1.1 - Fix wrong math & full screen drawing by PalPalych 14.03.2020
// v1.2 - Code optimisation + pseudo 3d by PalPalych 21.04.2020
#define e_sns_DENSE (32U) // плотность снега - меньше = плотнее

void stormRoutine2()// (bool isColored) // сворачиваем 2 эффекта в 1
{
  #if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
    if (selectedSettings){
      uint8_t tmp = 175U+random8(39U);
      if (tmp & 0x01)
        setModeSettings(50U+random8(51U), tmp);
      else
        setModeSettings(50U+random8(24U), tmp);
    }
  #endif //#if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)

bool isColored = modes[currentMode].Speed & 0x01; // сворачиваем 2 эффекта в 1
  // заполняем головами комет
  uint8_t Saturation = 0U;    // цвет хвостов
  uint8_t e_TAIL_STEP = 127U; // длина хвоста
  if (isColored)
    Saturation = modes[currentMode].Scale * 2.55;
  else
  {
    e_TAIL_STEP = 255U - modes[currentMode].Scale * 2.5;
  }
  for (uint8_t x = 0U; x < pWIDTH - 1U; x++) // fix error i != 0U
  {
    if (!random8(e_sns_DENSE) &&
        !getPixColorXY(wrapX(x), pHEIGHT - 1U) &&
        !getPixColorXY(wrapX(x + 1U), pHEIGHT - 1U) &&
        !getPixColorXY(wrapX(x - 1U), pHEIGHT - 1U))
    {
      drawPixelXY(x, pHEIGHT - 1U, CHSV(random8(), Saturation, random8(64U, 255U)));
    }
  }

  // сдвигаем по диагонали
  for (uint8_t y = 0U; y < pHEIGHT - 1U; y++)
  {
    for (uint8_t x = 0; x < pWIDTH; x++)
    {
      drawPixelXY(wrapX(x + 1U), y, getPixColorXY(x, y + 1U));
    }
  }

  // уменьшаем яркость верхней линии, формируем "хвосты"
  for (uint8_t i = 0U; i < pWIDTH; i++)
  {
    fadePixel(i, pHEIGHT - 1U, e_TAIL_STEP);
  }
}

// ================= fx3: ColorCometRoutine =================

// Кометы белые и одноцветные
void ColorCometRoutine() {      // <- ******* для оригинальной прошивки Gunner47 ******* (раскомментить/закоментить)
  #if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
    if (selectedSettings){
      setModeSettings(random8(20U) ? 1U+random8(99U) : 100U, 185U+random8(51U));
    }
  #endif //#if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
  
  dimAll(254U); // < -- затухание эффекта для последующего кадра
  CRGB _eNs_color = CRGB::White;

  if (modes[currentMode].Scale < 100) _eNs_color = CHSV((modes[currentMode].Scale) * 2.57, 255, 255); // 2.57 вместо 2.55, потому что при 100 будет белый цвет
  leds[XY(CENTER_X_MINOR, CENTER_Y_MINOR)] += _eNs_color;
  leds[XY(CENTER_X_MINOR + 1, CENTER_Y_MINOR)] += _eNs_color;
  leds[XY(CENTER_X_MINOR, CENTER_Y_MINOR + 1)] += _eNs_color;
  leds[XY(CENTER_X_MINOR + 1, CENTER_Y_MINOR + 1)] += _eNs_color;

  // Noise
  noise32_x[0] += 1500;
  noise32_y[0] += 1500;
  noise32_z[0] += 1500;
  scale32_x[0] = 8000;
  scale32_y[0] = 8000;
  FillNoise(0);
  MoveFractionalNoiseX(pWIDTH / 2U - 1U);
  MoveFractionalNoiseY(pHEIGHT / 2U - 1U);
}

// ================= fx3: BBallsRoutine =================

// --------------------------- эффект мячики ----------------------
//  BouncingBalls2014 is a program that lets you animate an LED strip
//  to look like a group of bouncing balls
//  Daniel Wilson, 2014
//  https://github.com/githubcdr/Arduino/blob/master/bouncingballs/bouncingballs.ino
//  With BIG thanks to the FastLED community!
//  адаптация от SottNick
#define bballsGRAVITY           (-9.81)              // Downward (negative) acceleration of gravity in m/s^2
#define bballsH0                (1)                  // Starting height, in meters, of the ball (strip length)
//#define enlargedOBJECT_MAX_COUNT            (pWIDTH * 2)          // максимальное количество мячиков прикручено при адаптации для бегунка Масштаб
//uint8_t enlargedObjectNUM;                                   // Number of bouncing balls you want (recommend < 7, but 20 is fun in its own way) ... количество мячиков теперь задаётся бегунком, а не константой
//uint8_t bballsCOLOR[enlargedOBJECT_MAX_COUNT] ;                   // прикручено при адаптации для разноцветных мячиков
//будем использовать uint8_t trackingObjectHue[trackingOBJECT_MAX_COUNT];
//uint8_t bballsX[enlargedOBJECT_MAX_COUNT] ;                       // прикручено при адаптации для распределения мячиков по радиусу лампы
//будем использовать uint8_t trackingObjectState[trackingOBJECT_MAX_COUNT];
//bool trackingObjectIsShift[enlargedOBJECT_MAX_COUNT] ;                      // прикручено при адаптации для того, чтобы мячики не стояли на месте
float bballsVImpact0 = SQRT_VARIANT( -2 * bballsGRAVITY * bballsH0 );  // Impact velocity of the ball when it hits the ground if "dropped" from the top of the strip
//float bballsVImpact[enlargedOBJECT_MAX_COUNT] ;                   // As time goes on the impact velocity will change, so make an array to store those values
//будем использовать float trackingObjectSpeedY[trackingOBJECT_MAX_COUNT];
//uint16_t   bballsPos[enlargedOBJECT_MAX_COUNT] ;                       // The integer position of the dot on the strip (LED index)
//будем использовать float trackingObjectPosY[trackingOBJECT_MAX_COUNT];
//long  enlargedObjectTime[enlargedOBJECT_MAX_COUNT] ;                     // The clock time of the last ground strike
//float bballsCOR[enlargedOBJECT_MAX_COUNT] ;                       // Coefficient of Restitution (bounce damping)
//будем использовать float trackingObjectShift[trackingOBJECT_MAX_COUNT];

void BBallsRoutine() {
  if (loadingFlag)
  {
    #if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
      if (selectedSettings){
        setModeSettings(26U+random8(32U), random8(3U) ? ((random8(4U) ? 127U : 0U) + 9U + random8(12U)) : (random8(4U) ? 255U : 127U));
      }
    #endif //#if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)

    loadingFlag = false;
    //FastLED.clear();
    enlargedObjectNUM = (modes[currentMode].Scale - 1U) / 99.0 * (enlargedOBJECT_MAX_COUNT - 1U) + 1U;
    if (enlargedObjectNUM > enlargedOBJECT_MAX_COUNT) enlargedObjectNUM = enlargedOBJECT_MAX_COUNT;
    for (uint8_t i = 0 ; i < enlargedObjectNUM ; i++) {             // Initialize variables
      trackingObjectHue[i] = random8();
      trackingObjectState[i] = random8(0U, pWIDTH);
      enlargedObjectTime[i] = millis();
      trackingObjectPosY[i] = 0U;                                // Balls start on the ground
      trackingObjectSpeedY[i] = bballsVImpact0;                // And "pop" up at vImpact0
      trackingObjectShift[i] = 0.90 - float(i) / pow(enlargedObjectNUM, 2); // это, видимо, прыгучесть. для каждого мячика уникальная изначально
      trackingObjectIsShift[i] = false;
      hue2 = (modes[currentMode].Speed > 127U) ? 255U : 0U;                                           // цветные или белые мячики
      hue = (modes[currentMode].Speed == 128U) ? 255U : 254U - modes[currentMode].Speed % 128U * 2U;  // скорость угасания хвостов 0 = моментально
    }
  }
  
  float bballsHi;
  float bballsTCycle;
  if (deltaValue++ & 0x01) deltaHue++; // постепенное изменение оттенка мячиков (закомментировать строчку, если не нужно)
  dimAll(hue);
  for (uint8_t i = 0 ; i < enlargedObjectNUM ; i++) {
    //leds[XY(trackingObjectState[i], trackingObjectPosY[i])] = CRGB::Black; // off for the next loop around  // теперь пиксели гасятся в dimAll()

    bballsTCycle =  (millis() - enlargedObjectTime[i]) / 1000. ; // Calculate the time since the last time the ball was on the ground

    // A little kinematics equation calculates positon as a function of time, acceleration (gravity) and intial velocity
    //bballsHi = 0.5 * bballsGRAVITY * pow(bballsTCycle, 2) + trackingObjectSpeedY[i] * bballsTCycle;
    bballsHi = 0.5 * bballsGRAVITY * bballsTCycle * bballsTCycle + trackingObjectSpeedY[i] * bballsTCycle;

    if ( bballsHi < 0 ) {
      enlargedObjectTime[i] = millis();
      bballsHi = 0; // If the ball crossed the threshold of the "ground," put it back on the ground
      trackingObjectSpeedY[i] = trackingObjectShift[i] * trackingObjectSpeedY[i] ; // and recalculate its new upward velocity as it's old velocity * COR

      if ( trackingObjectSpeedY[i] < 0.01 ) // If the ball is barely moving, "pop" it back up at vImpact0
      {
        trackingObjectShift[i] = 0.90 - float(random8(9U)) / pow(random8(4U, 9U), 2); // сделал, чтобы мячики меняли свою прыгучесть каждый цикл
        trackingObjectIsShift[i] = trackingObjectShift[i] >= 0.89;                             // если мячик максимальной прыгучести, то разрешаем ему сдвинуться
        trackingObjectSpeedY[i] = bballsVImpact0;
      }
    }

    //trackingObjectPosY[i] = round( bballsHi * (pHEIGHT - 1) / bballsH0); были жалобы, что эффект вылетает
    trackingObjectPosY[i] = constrain(round( bballsHi * (pHEIGHT - 1) / bballsH0), 0, pHEIGHT - 1);             // Map "h" to a "pos" integer index position on the LED strip
    if (trackingObjectIsShift[i] && (trackingObjectPosY[i] == pHEIGHT - 1)) {                  // если мячик получил право, то пускай сдвинется на максимальной высоте 1 раз
      trackingObjectIsShift[i] = false;
      if (trackingObjectHue[i] & 0x01) {                                       // нечётные налево, чётные направо
        if (trackingObjectState[i] == 0U) trackingObjectState[i] = pWIDTH - 1U;
        else --trackingObjectState[i];
      } else {
        if (trackingObjectState[i] == pWIDTH - 1U) trackingObjectState[i] = 0U;
        else ++trackingObjectState[i];
      }
    }
    leds[XY(trackingObjectState[i], trackingObjectPosY[i])] = CHSV(trackingObjectHue[i] + deltaHue, hue2, 255U);
    //drawPixelXY(trackingObjectState[i], trackingObjectPosY[i], CHSV(trackingObjectHue[i] + deltaHue, hue2, 255U));  //на случай, если останутся жалобы, что эффект вылетает
  }
}

// ================= fx3: mapsin8 =================

// --------------------------- эффект спирали ----------------------
/*
 * Aurora: https://github.com/pixelmatix/aurora
 * https://github.com/pixelmatix/aurora/blob/sm3.0-64x64/PatternSpiro.h
 * Copyright (c) 2014 Jason Coon
 * Неполная адаптация SottNick
 */
    byte spirotheta1 = 0;
    byte spirotheta2 = 0;
//    byte spirohueoffset = 0; // будем использовать переменную сдвига оттенка hue из эффектов Радуга
    

    const uint8_t spiroradiusx = pWIDTH / 4;// - 1;
    const uint8_t spiroradiusy = pHEIGHT / 4;// - 1;
    
    const uint8_t spirocenterX = pWIDTH / 2;
    const uint8_t spirocenterY = pHEIGHT / 2;
    
    const uint8_t spirominx = spirocenterX - spiroradiusx;
    const uint8_t spiromaxx = spirocenterX + spiroradiusx - (pWIDTH%2 == 0 ? 1:0);//+ 1;
    const uint8_t spirominy = spirocenterY - spiroradiusy;
    const uint8_t spiromaxy = spirocenterY + spiroradiusy - (pHEIGHT%2 == 0 ? 1:0);//+ 1;

    uint8_t spirocount = 1;
    uint8_t spirooffset = 256 / spirocount;
    boolean spiroincrement = false;

    boolean spirohandledChange = false;

uint8_t mapsin8(uint8_t theta, uint8_t lowest = 0, uint8_t highest = 255) {
  uint8_t beatsin = sin8(theta);
  uint8_t rangewidth = highest - lowest;
  uint8_t scaledbeat = scale8(beatsin, rangewidth);
  uint8_t result = lowest + scaledbeat;
  return result;
}

// ================= fx3: mapcos8 =================

uint8_t mapcos8(uint8_t theta, uint8_t lowest = 0, uint8_t highest = 255) {
  uint8_t beatcos = cos8(theta);
  uint8_t rangewidth = highest - lowest;
  uint8_t scaledbeat = scale8(beatcos, rangewidth);
  uint8_t result = lowest + scaledbeat;
  return result;
}

// ================= fx3: spiroRoutine =================
  
void spiroRoutine() {
    if (loadingFlag)
    {
      #if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
        if (selectedSettings){
          uint8_t rnd = random8(6U);
          if (rnd > 1U) rnd++;
          if (rnd > 3U) rnd++;
          setModeSettings(rnd*11U+3U, random8(10U) ? 2U+random8(26U) : 255U);
        }
      #endif //#if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)

      loadingFlag = false;
      setCurrentPalette();
    }
      
      blurScreen(20); // @Palpalych советует делать размытие
      dimAll(255U - modes[currentMode].Speed / 10);

      boolean change = false;
      
      for (uint8_t i = 0; i < spirocount; i++) {
        uint8_t x = mapsin8(spirotheta1 + i * spirooffset, spirominx, spiromaxx);
        uint8_t y = mapcos8(spirotheta1 + i * spirooffset, spirominy, spiromaxy);

        uint8_t x2 = mapsin8(spirotheta2 + i * spirooffset, x - spiroradiusx, x + spiroradiusx);
        uint8_t y2 = mapcos8(spirotheta2 + i * spirooffset, y - spiroradiusy, y + spiroradiusy);


       //CRGB color = ColorFromPalette( PartyColors_p, (hue + i * spirooffset), 128U); // вообще-то палитра должна постоянно меняться, но до адаптации этого руки уже не дошли
       //CRGB color = ColorFromPalette(*curPalette, hue + i * spirooffset, 128U); // вот так уже прикручена к бегунку Масштаба. за
       //leds[XY(x2, y2)] += color;
if (x2<pWIDTH && y2<pHEIGHT) // добавил проверки. не знаю, почему эффект подвисает без них
        leds[XY(x2, y2)] += (CRGB)ColorFromPalette(*curPalette, hue + i * spirooffset);
        
        if((x2 == spirocenterX && y2 == spirocenterY) ||
           (x2 == spirocenterX && y2 == spirocenterY)) change = true;
      }

      spirotheta2 += 2;

//      EVERY_N_MILLIS(12) { маловата задержочка
        spirotheta1 += 1;
//      }

      EVERY_N_MILLIS(75) {
        if (change && !spirohandledChange) {
          spirohandledChange = true;
          
          if (spirocount >= pWIDTH || spirocount == 1) spiroincrement = !spiroincrement;

          if (spiroincrement) {
            if(spirocount >= 4)
              spirocount *= 2;
            else
              spirocount += 1;
          }
          else {
            if(spirocount > 4)
              spirocount /= 2;
            else
              spirocount -= 1;
          }

          spirooffset = 256 / spirocount;
        }
        
        if(!change) spirohandledChange = false;
      }

//      EVERY_N_MILLIS(33) { маловата задержочка
        hue += 1;
//      }
}

// ================= fx3: RainRoutine =================

// "Ливень" для 32x8: цветные капли с затухающими хвостами (своя реализация)
void RainRoutine()
{
  if (loadingFlag) {
    loadingFlag = false;
    FastLED.clear();
  }

  uint8_t hueBase = (uint8_t)(modes[currentMode].Scale * 2.4);   // цвет капель от "Масштаба"
  uint8_t fade    = 90 - (modes[currentMode].Speed >> 2);        // чем больше - тем короче хвост
  if (fade < 20) fade = 20;

  fadeToBlackBy(leds, NUM_LEDS, fade);

  uint8_t drops = 1 + (modes[currentMode].Speed >> 6);           // 1..4 капли за кадр
  for (uint8_t i = 0; i < drops; i++) {
    if (random8(0, 3) != 0) {
      uint8_t x = random8(0, pWIDTH);
      uint8_t h = hueBase + random8(0, 20);
      drawPixelXY(x, pHEIGHT - 1, CHSV(h, 255, 255));
    }
  }

  shiftDown();
}


// ================= fx3: whirlRoutine =================


// ============= ЭФФЕКТ ВИХРИ ===============
// https://github.com/pixelmatix/aurora/blob/master/PatternFlowField.h
// Адаптация (c) SottNick
// используются переменные эффекта Стая. Без него работать не будет.

//uint16_t ff_x; вынесены в общий пул
//uint16_t ff_y;
//uint16_t ff_z;

static const uint8_t ff_speed = 1; // чем выше этот параметр, тем короче переходы (градиенты) между цветами. 1 - это самое красивое
static const uint8_t ff_scale = 26; // чем больше этот параметр, тем больше "языков пламени" или как-то так. 26 - это норм
    
void whirlRoutine(bool oneColor) {
  if (loadingFlag)
  {
    #if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
      if (selectedSettings){
        if (oneColor)
          setModeSettings(random8(30U) ? 1U+random8(99U) : 100U, 221U+random8(32U));
        else{
          uint8_t tmp = random8(5U);
          if (tmp > 1U) tmp += 3U;
          setModeSettings(tmp*11U+3U, 221U+random8(32U));
        }
      }
    #endif //#if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)

    loadingFlag = false;
    setCurrentPalette();

      ff_x = random16();
      ff_y = random16();
      ff_z = random16();

      for (uint8_t i = 0; i < AVAILABLE_BOID_COUNT; i++) {
        boids[i] = Boid(random8(pWIDTH), 0);
      }
  } 
  dimAll(240);

  for (uint8_t i = 0; i < AVAILABLE_BOID_COUNT; i++) {
    Boid * boid = &boids[i];
    
    int ioffset = ff_scale * boid->location.x;
    int joffset = ff_scale * boid->location.y;

    byte angle = inoise8(ff_x + ioffset, ff_y + joffset, ff_z);

    boid->velocity.x = (float) sin8(angle) * 0.0078125 - 1.0;
    boid->velocity.y = -((float)cos8(angle) * 0.0078125 - 1.0);
    boid->update();
  
    if (oneColor)
      //drawPixelXY(boid->location.x, boid->location.y, CHSV(modes[currentMode].Scale * 2.55, (modes[currentMode].Scale == 100) ? 0U : 255U, 255U)); // цвет белый для .Scale=100
      drawPixelXYF(boid->location.x, boid->location.y, CHSV(modes[currentMode].Scale * 2.55, (modes[currentMode].Scale == 100) ? 0U : 255U, 255U)); // цвет белый для .Scale=100
    else
      //drawPixelXY(boid->location.x, boid->location.y, ColorFromPalette(*curPalette, angle + hue)); // + hue постепенно сдвигает палитру по кругу
      drawPixelXYF(boid->location.x, boid->location.y, ColorFromPalette(*curPalette, angle + hue)); // + hue постепенно сдвигает палитру по кругу

    if (boid->location.x < 0 || boid->location.x >= pWIDTH || boid->location.y < 0 || boid->location.y >= pHEIGHT) {
      boid->location.x = random(pWIDTH);
      boid->location.y = 0;
    }
  }

  EVERY_N_MILLIS(200) {
    hue++;
  }

  ff_x += ff_speed;
  ff_y += ff_speed;
  ff_z += ff_speed;
}

// ================= fx3: WaveRoutine =================

// ============= ЭФФЕКТ ВОЛНЫ ===============
// https://github.com/pixelmatix/aurora/blob/master/PatternWave.h
// Адаптация от (c) SottNick

    byte waveThetaUpdate = 0;
    byte waveThetaUpdateFrequency = 0;
    byte waveTheta = 0;

    byte hueUpdate = 0;
    byte hueUpdateFrequency = 0;
//    byte hue = 0; будем использовать сдвиг от эффектов Радуга

    byte waveRotation = 0;
    uint8_t waveScale = 256 / pWIDTH;
    uint8_t waveCount = 1;

void WaveRoutine() {
    if (loadingFlag)
    {
      #if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
        if (selectedSettings){
          uint8_t tmp = random8(5U);// 0, 1, 5, 6, 7 - остальные 4 палитры с чёрным цветом - будет мерцать (2, 3, 4, 8)
          if (tmp > 1U) tmp += 3U;
          setModeSettings(tmp*11U+1U+random8(4U), 220U+random8(17U)*2U);
        }
      #endif //#if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)

      loadingFlag = false;
      setCurrentPalette();//а вот тут явно накосячено. палитры наложены на угол поворота несинхронно, но исправлять особого смысла нет
     
      //waveRotation = random(0, 4);// теперь вместо этого регулятор Масштаб
      waveRotation = (modes[currentMode].Scale % 11U) % 4U;//(modes[currentMode].Scale - 1) / 25U;
      //waveCount = random(1, 3);// теперь вместо этого чётное/нечётное у регулятора Скорость
      waveCount = modes[currentMode].Speed & 0x01;//% 2;
      //waveThetaUpdateFrequency = random(1, 2);
      //hueUpdateFrequency = random(1, 6);      
    }
 
        dimAll(254);
  
        int n = 0;

        switch (waveRotation) {
            case 0:
                for (uint8_t x = 0; x < pWIDTH; x++) {
                    n = quadwave8(x * 2 + waveTheta) / waveScale;
                    drawPixelXY(x, n, ColorFromPalette(*curPalette, hue + x));
                    if (waveCount != 1)
                        drawPixelXY(x, pHEIGHT - 1 - n, ColorFromPalette(*curPalette, hue + x));
                }
                break;

            case 1:
                for (uint8_t y = 0; y < pHEIGHT; y++) {
                    n = quadwave8(y * 2 + waveTheta) / waveScale;
                    drawPixelXY(n, y, ColorFromPalette(*curPalette, hue + y));
                    if (waveCount != 1)
                        drawPixelXY(pWIDTH - 1 - n, y, ColorFromPalette(*curPalette, hue + y));
                }
                break;

            case 2:
                for (uint8_t x = 0; x < pWIDTH; x++) {
                    n = quadwave8(x * 2 - waveTheta) / waveScale;
                    drawPixelXY(x, n, ColorFromPalette(*curPalette, hue + x));
                    if (waveCount != 1)
                        drawPixelXY(x, pHEIGHT - 1 - n, ColorFromPalette(*curPalette, hue + x));
                }
                break;

            case 3:
                for (uint8_t y = 0; y < pHEIGHT; y++) {
                    n = quadwave8(y * 2 - waveTheta) / waveScale;
                    drawPixelXY(n, y, ColorFromPalette(*curPalette, hue + y));
                    if (waveCount != 1)
                        drawPixelXY(pWIDTH - 1 - n, y, ColorFromPalette(*curPalette, hue + y));
                }
                break;
        }


        if (waveThetaUpdate >= waveThetaUpdateFrequency) {
            waveThetaUpdate = 0;
            waveTheta++;
        }
        else {
            waveThetaUpdate++;
        }

        if (hueUpdate >= hueUpdateFrequency) {
            hueUpdate = 0;
            hue++;
        }
        else {
            hueUpdate++;
        }
        
        blurScreen(20); // @Palpalych советует делать размытие. вот в этом эффекте его явно не хватает...
}

// ================= fx3: Fire2018_2 =================

// ============= ЭФФЕКТ ОГОНЬ 2018 ===============
// https://gist.github.com/StefanPetrick/819e873492f344ebebac5bcd2fdd8aa8
// https://gist.github.com/StefanPetrick/1ba4584e534ba99ca259c1103754e4c5
// Адаптация от (c) SottNick

// parameters and buffer for the noise array
// (вместо закомментированных строк используются массивы и переменные от эффекта Кометы для экономии памяти)
//define NUM_LAYERS 2 // менять бесполезно, так как в коде чётко использовано 2 слоя
//uint32_t noise32_x[NUM_LAYERSMAX];
//uint32_t noise32_y[NUM_LAYERSMAX];
//uint32_t noise32_z[NUM_LAYERSMAX];
//uint32_t scale32_x[NUM_LAYERSMAX];
//uint32_t scale32_y[NUM_LAYERSMAX];
//uint8_t noise3d[NUM_LAYERSMAX][pWIDTH][pHEIGHT];
//uint8_t fire18heat[NUM_LEDS]; будем использовать вместо него ledsbuff[NUM_LEDS].r
// this finds the right index within a serpentine matrix

void Fire2018_2() {
//  const uint8_t CENTER_Y_MAJOR =  pHEIGHT / 2 + (pHEIGHT % 2);
//  const uint8_t CENTER_X_MAJOR =  pWIDTH / 2  + (pWIDTH % 2) ;

  #if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
    if (selectedSettings){
      setModeSettings(1U+random8(50U), 195U+random8(44U));
    }
  #endif //#if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)


  // some changing values
  uint16_t ctrl1 = inoise16(11 * millis(), 0, 0);
  uint16_t ctrl2 = inoise16(13 * millis(), 100000, 100000);
  uint16_t  ctrl = ((ctrl1 + ctrl2) / 2);

  // parameters for the heatmap
  uint16_t speed = 25;
  noise32_x[0] = 3 * ctrl * speed;
  noise32_y[0] = 20 * millis() * speed;
  noise32_z[0] = 5 * millis() * speed ;
  scale32_x[0] = ctrl1 / 2;
  scale32_y[0] = ctrl2 / 2;

  //calculate the noise data
  uint8_t layer = 0;

  for (uint8_t i = 0; i < pWIDTH; i++) {
    uint32_t ioffset = scale32_x[layer] * (i - CENTER_X_MAJOR);
    for (uint8_t j = 0; j < pHEIGHT; j++) {
      uint32_t joffset = scale32_y[layer] * (j - CENTER_Y_MAJOR);
      uint16_t data = ((inoise16(noise32_x[layer] + ioffset, noise32_y[layer] + joffset, noise32_z[layer])) + 1);
      noise3d[layer][i][j] = data >> 8;
    }
  }

  // parameters for te brightness mask
  speed = 20;
  noise32_x[1] = 3 * ctrl * speed;
  noise32_y[1] = 20 * millis() * speed;
  noise32_z[1] = 5 * millis() * speed ;
  scale32_x[1] = ctrl1 / 2;
  scale32_y[1] = ctrl2 / 2;

  //calculate the noise data
  layer = 1;
  for (uint8_t i = 0; i < pWIDTH; i++) {
    uint32_t ioffset = scale32_x[layer] * (i - CENTER_X_MAJOR);
    for (uint8_t j = 0; j < pHEIGHT; j++) {
      uint32_t joffset = scale32_y[layer] * (j - CENTER_Y_MAJOR);
      uint16_t data = ((inoise16(noise32_x[layer] + ioffset, noise32_y[layer] + joffset, noise32_z[layer])) + 1);
      noise3d[layer][i][j] = data >> 8;
    }
  }

  // draw lowest line - seed the fire
  for (uint8_t x = 0; x < pWIDTH; x++) {
    ledsbuff[XY(x, pHEIGHT - 1)].r =  noise3d[0][pWIDTH - 1 - x][CENTER_Y_MAJOR - 1]; // хз, почему взято с середины. вожможно, нужно просто с 7 строки вне зависимости от высоты матрицы
  }


  //copy everything one line up
  for (uint8_t y = 0; y < pHEIGHT - 1; y++) {
    for (uint8_t x = 0; x < pWIDTH; x++) {
      ledsbuff[XY(x, y)].r = ledsbuff[XY(x, y + 1)].r;
    }
  }

  //dim
  for (uint8_t y = 0; y < pHEIGHT - 1; y++) {
    for (uint8_t x = 0; x < pWIDTH; x++) {
      uint8_t dim = noise3d[0][x][y];
      // high value = high flames
      dim = dim / 1.7;
      dim = 255 - dim;
      ledsbuff[XY(x, y)].r = scale8(ledsbuff[XY(x, y)].r , dim);
    }
  }

  for (uint8_t y = 0; y < pHEIGHT; y++) {
    for (uint8_t x = 0; x < pWIDTH; x++) {
      // map the colors based on heatmap
      //leds[XY(x, pHEIGHT - 1 - y)] = CRGB( ledsbuff[XY(x, y)].r, 1 , 0);
      //leds[XY(x, pHEIGHT - 1 - y)] = CRGB( ledsbuff[XY(x, y)].r, ledsbuff[XY(x, y)].r * 0.153, 0);// * 0.153 - лучший оттенок
      leds[XY(x, pHEIGHT - 1 - y)] = CRGB( ledsbuff[XY(x, y)].r, (float)ledsbuff[XY(x, y)].r * modes[currentMode].Scale * 0.01, 0);
      

      //пытался понять, как регулировать оттенок пламени...
      //  if (modes[currentMode].Scale > 50)
      //    leds[XY(x, pHEIGHT - 1 - y)] = CRGB( ledsbuff[XY(x, y)].r, ledsbuff[XY(x, y)].r * (modes[currentMode].Scale % 50)  * 0.051, 0);
      //  else
      //    leds[XY(x, pHEIGHT - 1 - y)] = CRGB( ledsbuff[XY(x, y)].r, 1 , ledsbuff[XY(x, y)].r * modes[currentMode].Scale * 0.051);
      //примерно понял
   
      // dim the result based on 2nd noise layer
      leds[XY(x, pHEIGHT - 1 - y)].nscale8(noise3d[1][x][y]);
    }
  }

}

// ================= fx3: bounceRoutine =================

// ============= BOUNCE / ПРЫЖКИ / МЯЧИКИ БЕЗ ГРАНИЦ ===============
// Aurora : https://github.com/pixelmatix/aurora/blob/master/PatternBounce.h
// Copyright(c) 2014 Jason Coon
// v1.0 - Updating for GuverLamp v1.7 by Palpalych 14.04.2020
//#define e_bnc_COUNT (pWIDTH) // теперь enlargedObjectNUM. хз, почему использовалась ширина матрицы тут, если по параметру идёт обращение к массиву boids, у которого может быть меньший размер
#define e_bnc_SIDEJUMP (true)
PVector gravity = PVector(0, -0.0125);
void bounceRoutine()
{
  if (loadingFlag) {
    #if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
      if (selectedSettings){
        setModeSettings(random8(9U)*11U+3U+random8(9U), random8(4U) ? 3U+random8(26U) : 255U);
      }
    #endif //#if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)

    loadingFlag = false;
    setCurrentPalette();
    //hue2 = 255U - scale8(64U, myScale8(modes[currentMode].Scale * 2.55));
    //hue2 = 254U - ((modes[currentMode].Scale - 1U) % 11U) * 3;
    enlargedObjectNUM = (modes[currentMode].Scale - 1U) % 11U / 10.0 * (AVAILABLE_BOID_COUNT - 1U) + 1U;
    uint8_t colorWidth = 256U / enlargedObjectNUM;
    for (uint8_t i = 0; i < enlargedObjectNUM; i++)
    {
      Boid boid = Boid(i % pWIDTH, 0);//random8(pHEIGHT));//pHEIGHT / 8
      boid.velocity.x = 0;
      //boid.location.y = 0;//(pHEIGHT -1) / 4;
      boid.velocity.y = i * -0.01;
      boid.colorIndex = colorWidth * i;
      boid.maxforce = 10;
      boid.maxspeed = 10;
      boids[i] = boid;
    }
  }
  blurScreen(beatsin8(5U, 1U, 5U));
  dimAll(255U - modes[currentMode].Speed); // dimAll(hue2);
  for (uint8_t i = 0; i < enlargedObjectNUM; i++)
  {
    Boid boid = boids[i];
    boid.applyForce(gravity);
    boid.update();
    if (boid.location.x >= pWIDTH) boid.location.x = boid.location.x - pWIDTH; // это только
    else if (boid.location.x < 0) boid.location.x = boid.location.x + pWIDTH; // для субпиксельной версии
    CRGB color = ColorFromPalette(*curPalette, boid.colorIndex); // boid.colorIndex + hue
    //drawPixelXY((uint32_t)(boid.location.x) % pWIDTH, boid.location.y, color);
    //drawPixelXYFseamless(boid.location.x, boid.location.y, color); вот это я тупанул
    drawPixelXYF(boid.location.x, boid.location.y, color);

    if (boid.location.y <= 0)
    {
      boid.location.y = 0;
      boid.velocity.y = -boid.velocity.y;
      boid.velocity.x *= 0.9;
      if (!random8() || boid.velocity.y < 0.01)
      {
#if e_bnc_SIDEJUMP
        boid.applyForce(PVector((float)random(127) / 255 - 0.25, (float)random(255) / 255));
#else
        boid.applyForce(PVector(0, (float)random(255) / 255));
#endif
      }
    }
    boids[i] = boid;
  }
//  EVERY_N_MILLIS(20)
//  {
//  hue++;
//  }
}

// ================= fx3: LavaLampGetspeed =================

// ------------------------------ ЭФФЕКТ ЛАВОВАЯ ЛАМПА ----------------------
// (c) SottNick

//float trackingObjectPosX[enlargedOBJECT_MAX_COUNT];                         // координата по Х
//float trackingObjectPosY[enlargedOBJECT_MAX_COUNT];                         // координата по Y
//float trackingObjectSpeedY[enlargedOBJECT_MAX_COUNT];                   // скорость движения пузыря
//float trackingObjectShift[enlargedOBJECT_MAX_COUNT];                       // радиус пузыря ... мог бы быть, если бы круги рисовались нормально

void LavaLampGetspeed(uint8_t l) {
  //trackingObjectSpeedY[l] = (float)random8(1, 11) / 10.0; // скорость пузырей 10 градаций?
  trackingObjectSpeedY[l] = (float)random8(5, 11) / (257U - modes[currentMode].Speed) / 4.0; // если скорость кадров фиксированная
}

// ================= fx3: drawBlob =================
void drawBlob(uint8_t l, CRGB color) { //раз круги нарисовать не получается, будем попиксельно вырисовывать 2 варианта пузырей
  if (trackingObjectShift[l] == 2)
    {
      for (int8_t x = -2; x < 3; x++)
        for (int8_t y = -2; y < 3; y++)
          if (abs(x)+abs(y) < 4)
            drawPixelXYF(fmod(trackingObjectPosX[l]+x +pWIDTH,pWIDTH), trackingObjectPosY[l]+y, color);
    }
  else
    {
      for (int8_t x = -1; x < 3; x++)
        for (int8_t y = -1; y < 3; y++)
          if (!(x==-1 && (y==-1 || y==2) || x==2 && (y==-1 || y==2)))
            drawPixelXYF(fmod(trackingObjectPosX[l]+x +pWIDTH,pWIDTH), trackingObjectPosY[l]+y, color);
    }
}

// ================= fx3: LavaLampRoutine =================

void LavaLampRoutine(){
  //unsigned num = map(scale, 0U, 255U, 6U, sizeof(boids) / sizeof(*boids));
  if (loadingFlag)
  {
    #if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
      if (selectedSettings){
        setModeSettings(random8(30U) ? (random8(3U) ? 2U+random8(98U) : 1U) : 100U, 50U+random8(196U));
      }
    #endif //#if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
    
    loadingFlag = false;
    //enlargedObjectNUM = (modes[currentMode].Scale - 1U) / 99.0 * (enlargedOBJECT_MAX_COUNT - 1U) + 1U;
    //if (enlargedObjectNUM > enlargedOBJECT_MAX_COUNT)
    //  enlargedObjectNUM = enlargedOBJECT_MAX_COUNT;
    //if (enlargedObjectNUM < 2U) enlargedObjectNUM = 2U;
    enlargedObjectNUM = (pWIDTH / 2) -  ((pWIDTH - 1) & 0x01);

    uint8_t shift = random8(2);
    for (uint8_t i = 0; i < enlargedObjectNUM; i++) {
      //LavaLampRestart_leaper(i);
      trackingObjectPosY[i] = 0;//random8(pHEIGHT);
      trackingObjectPosX[i] = i * 2U + shift;
      LavaLampGetspeed(i);
      //trackingObjectShift[i] = 1.0 + 0.2 * random8(8); // присваивается случайный радиус пузырям от 1 до 2,5
      trackingObjectShift[i] = random8(1,3); // присваивается случайный целочисленный радиус пузырям от 1 до 2
    }
    if (modes[currentMode].Scale != 1U)
      hue = modes[currentMode].Scale * 2.57;
  }
  if (modes[currentMode].Scale == 1U)
    {
      hue2++;
      if (hue2 % 0x10 == 0U)
        hue++;
    }
  CRGB color = CHSV(hue, (modes[currentMode].Scale < 100U) ? 255U : 0U, 255U);
  //CRGB halfcolor = CHSV(hue, 255U, 1275U);
 
  FastLED.clear();

  for (uint8_t i = 0; i < enlargedObjectNUM; i++) { //двигаем по аналогии с https://jiwonk.im/lavalamp/
    //LavaLampMove_leaper(i);
    if (trackingObjectPosY[i] + trackingObjectShift[i] >= pHEIGHT - 1)
       trackingObjectPosY[i] += (trackingObjectSpeedY[i] * ((pHEIGHT - 1 - trackingObjectPosY[i]) / trackingObjectShift[i] + 0.005));
    else if (trackingObjectPosY[i] - trackingObjectShift[i] <= 0)
       trackingObjectPosY[i] += (trackingObjectSpeedY[i] * (trackingObjectPosY[i] / trackingObjectShift[i] + 0.005));
    else
       trackingObjectPosY[i] += trackingObjectSpeedY[i];

    // bounce off the floor and ceiling?
    if (trackingObjectPosY[i] < 0.01){                   // почему-то при нуле появляется мерцание (один кадр, еле заметно)
      LavaLampGetspeed(i);
      //trackingObjectShift[i] = 1+2*trackingObjectSpeedY[i]; менять радиус после отскока - плохая идея
      trackingObjectPosY[i] = 0.01;
      }
    else if (trackingObjectPosY[i] > pHEIGHT - 1.01){     // тоже на всякий пожарный
      LavaLampGetspeed(i);
      //trackingObjectShift[i] = 1+2*trackingObjectSpeedY[i]; менять радиус после отскока - плохая идея
      trackingObjectSpeedY[i] = -trackingObjectSpeedY[i];
      trackingObjectPosY[i] = pHEIGHT - 1.01;
      }
  
/*    
    // рисуем пузыри откружностями - получаются не круги, а неопознанные объекты
    for (uint8_t r = 1; r < trackingObjectShift[i]; r++)
      drawCircleF(trackingObjectPosX[i], trackingObjectPosY[i], r, color);
    drawCircleF(trackingObjectPosX[i], trackingObjectPosY[i], trackingObjectShift[i], color);
    drawPixelXYF(trackingObjectPosX[i], trackingObjectPosY[i], color); // центральная точка
*/    
    drawBlob(i, color); // раз круги выглядят убого, рисуем попиксельно 2 размера пузырей
  };

/*
  // инвертируем всё (получается какая-то хрень)
  uint8_t tsue = (modes[currentMode].Scale < 100U) ? 255U : 0U;
if (modes[currentMode].Brightness & 0x01)  
  for (uint16_t i = 0U; i < NUM_LEDS; i++)
    leds[i] = CHSV(hue, tsue, 255U - leds[i].getLuma());
else
  for (uint16_t i = 0U; i < NUM_LEDS; i++)
    leds[i] = CHSV(hue, tsue, 255U - leds[i].getAverageLight());  
*/

  blurScreen(20);
}

// ================= fx3: wu_pixel =================

// ----------- Эффект "ДНК"
// База https://pastebin.com/jwvC1sNF адаптация и доработки kostyamat
// нормальные копирайты:
// https://pastebin.com/jwvC1sNF
//2 DNA spiral with subpixel
//16x16 rgb led matrix demo
//Yaroslaw Turbin 04.09.2020
//https://vk.com/ldirko
//https://www.reddit.com/user/ldirko/
//https://www.reddit.com/r/FastLED/comments/gogs4n/i_made_7x11_matrix_for_my_ntp_clock_project_then/
 
//this is update for DNA procedure https://pastebin.com/Qa8A5NvW
//add subpixel render foк nice smooth look

void wu_pixel(uint32_t x, uint32_t y, CRGB * col) {      //awesome wu_pixel procedure by reddit u/sutaburosu
  // extract the fractional parts and derive their inverses
  uint8_t xx = x & 0xff, yy = y & 0xff, ix = 255 - xx, iy = 255 - yy;
  // calculate the intensities for each affected pixel
  #define WU_WEIGHT(a,b) ((uint8_t) (((a)*(b)+(a)+(b))>>8))
  uint8_t wu[4] = {WU_WEIGHT(ix, iy), WU_WEIGHT(xx, iy),
                   WU_WEIGHT(ix, yy), WU_WEIGHT(xx, yy)};
  // multiply the intensities by the colour, and saturating-add them to the pixels
  for (uint8_t i = 0; i < 4; i++) {
    uint16_t xy = XY((x >> 8) + (i & 1), (y >> 8) + ((i >> 1) & 1));
    if (xy < NUM_LEDS){
      leds[xy].r = qadd8(leds[xy].r, col->r * wu[i] >> 8);
      leds[xy].g = qadd8(leds[xy].g, col->g * wu[i] >> 8);
      leds[xy].b = qadd8(leds[xy].b, col->b * wu[i] >> 8);
    }
  }
}

// ================= fx3: DNARoutine =================

void DNARoutine()
{
  if (loadingFlag)
  {
    #if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
      if (selectedSettings){
        setModeSettings(1U+random8(100U), 1U+random8(200U));
      }
    #endif //#if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
    loadingFlag = false;
    step = map8(modes[currentMode].Speed, 10U, 60U);
    hue = modes[currentMode].Scale;
    deltaHue = hue > 50U;
    if (deltaHue)
      hue = 101U - hue;
    hue = 255U - map( 51U - hue, 1U, 50U, 0, 255U);
  }
  double freq = 3000;
  float mn =255.0/13.8;
  
  fadeToBlackBy(leds, NUM_LEDS, step);
  uint16_t ms = millis();
  
if (deltaHue)
  for (uint8_t i = 0; i < pWIDTH; i++)
  {
    uint32_t x = beatsin16(step, 0, (pHEIGHT - 1) * 256, 0, i * freq);
    uint32_t y = i * 256;
    uint32_t x1 = beatsin16(step, 0, (pHEIGHT - 1) * 256, 0, i * freq + 32768);

    CRGB col = CHSV(ms / 29 + i * 255 / (pWIDTH - 1), 255, qadd8(hue, beatsin8(step, 60, 255U, 0, i * mn)));
    CRGB col1 = CHSV(ms / 29 + i * 255 / (pWIDTH - 1) + 128, 255, qadd8(hue, beatsin8(step, 60, 255U, 0, i * mn + 128)));
    wu_pixel (y , x, &col);
    wu_pixel (y , x1, &col1);
  }
else
  for (uint8_t i = 0; i < pHEIGHT; i++)
  {
    uint32_t x = beatsin16(step, 0, (pWIDTH - 1) * 256, 0, i * freq);
    uint32_t y = i * 256;
    uint32_t x1 = beatsin16(step, 0, (pWIDTH - 1) * 256, 0, i * freq + 32768);

    CRGB col = CHSV(ms / 29 + i * 255 / (pHEIGHT - 1), 255, qadd8(hue, beatsin8(step, 60, 255U, 0, i * mn)));
    CRGB col1 = CHSV(ms / 29 + i * 255 / (pHEIGHT - 1) + 128, 255, qadd8(hue, beatsin8(step, 60, 255U, 0, i * mn + 128)));
    wu_pixel (x , y, &col);
    wu_pixel (x1 , y, &col1);
  }

  blurScreen(16);
}

// ================= fx3: oscillatingRoutine =================

void oscillatingRoutine() {
  if (loadingFlag) {
    #if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
      if (selectedSettings){
        uint8_t tmp = random8(6U); // 4 палитры по 6? (0, 1, 6, 7) + цвет + смена цвета
        if (tmp < 4U){
          if (tmp > 1U) tmp += 4U;
          tmp = tmp * 6U + 1U;
        }
        else if (tmp == 4U)
          tmp = 51U + random8(49U);
        else
          tmp = 100U;
        setModeSettings(tmp, 185U+random8(40U));
      }
    #endif //#if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)

    loadingFlag = false;
    step = 0U;
    //setCurrentPalette();
    if (modes[currentMode].Scale > 100U) modes[currentMode].Scale = 100U; // чтобы не было проблем при прошивке без очистки памяти
    if (modes[currentMode].Scale <= 50U) 
      curPalette = palette_arr[(uint8_t)(modes[currentMode].Scale/50.0F * ((sizeof(palette_arr)/sizeof(TProgmemRGBPalette16 *))-0.01F))];
    //else
      //curPalette = firePalettes[(uint8_t)((modes[currentMode].Scale - 50)/50.0F * ((sizeof(firePalettes)/sizeof(TProgmemRGBPalette16 *))-0.01F))];
    
    
    //случайное заполнение
    for (uint8_t i = 0; i < pWIDTH; i++) {
      for (uint8_t j = 0; j < pHEIGHT; j++) {
        noise3d[1][i][j] = random8(3);
        noise3d[0][i][j] = noise3d[1][i][j];
      }
    }
  }

  hue++;
  CRGB currColors[3];
  if (modes[currentMode].Scale == 100U){
    currColors[0U] = CHSV(hue, 255U, 255U);
    currColors[1U] = CHSV(hue, 128U, 255U);
    currColors[2U] = CHSV(hue, 255U, 128U);
  }
  else if (modes[currentMode].Scale > 50U){
    //uint8_t temp = (modes[currentMode].Scale - 50U) * 1.275;
    currColors[0U] = CHSV((modes[currentMode].Scale - 50U) * 5.1, 255U, 255U);
    currColors[1U] = CHSV((modes[currentMode].Scale - 50U) * 5.1, 128U, 255U);
    currColors[2U] = CHSV((modes[currentMode].Scale - 50U) * 5.1, 255U, 128U);
  }
  else
    for (uint8_t c = 0; c < 3; c++)
      currColors[c] = ColorFromPalette(*curPalette, c * 85U + hue);
  FastLED.clear();
  
  // расчёт химической реакции и отрисовка мира
  uint16_t colorCount[3] = {0U, 0U, 0U};  
  for (uint8_t x = 0; x < pWIDTH; x++) {
      for (uint8_t y = 0; y < pHEIGHT; y++) {
          if (noise3d[0][x][y] == 0U){
             colorCount[0U]++;
             if (calcNeighbours(x, y, 1U) > 2U)
                noise3d[1][x][y] = 1U;
          }
          else if (noise3d[0][x][y] == 1U){
             colorCount[1U]++;
             if (calcNeighbours(x, y, 2U) > 2U)
                noise3d[1][x][y] = 2U;
          }
          else {//if (noise3d[0][x][y] == 2U){
             colorCount[2U]++;
             if (calcNeighbours(x, y, 0U) > 2U)
                noise3d[1][x][y] = 0U;
          }
          drawPixelXYFseamless((float)x + 0.5, (float)y + 0.5, currColors[noise3d[1][x][y]]);
      }
  }

  // проверка зацикливания
  if (colorCount[0] == deltaHue && colorCount[1] == deltaHue2 && colorCount[2] == deltaValue){
    step++;
    if (step > 10U){
      if (colorCount[0] < colorCount[1])
        step = 0;
      else
        step = 1;
      if (colorCount[2] < colorCount[step])
        step = 2;
      colorCount[step] = 0U;
      step = 0U;
    }
  }
  else
    step = 0U;
    
  // вброс хаоса
  if (hue == hue2){// чтобы не каждый ход
    hue2 += random8(220U) + 36U;
    uint8_t tx = random8(pWIDTH);
    deltaHue = noise3d[1][tx][0U] + 1U;
    if (deltaHue > 2U) deltaHue = 0U;
    noise3d[1][tx][0U] = deltaHue;
    noise3d[1][(tx + 1U) % pWIDTH][0U] = deltaHue;
    noise3d[1][(tx + 2U) % pWIDTH][0U] = deltaHue;
  }
  
  deltaHue = colorCount[0];
  deltaHue2 = colorCount[1];
  deltaValue = colorCount[2];
  
  // вброс исчезнувшего цвета
  for (uint8_t c = 0; c < 3; c++)
  {
    if (colorCount[c] < 6U){
      uint8_t tx = random8(pWIDTH);
      uint8_t ty = random8(pHEIGHT);
      if (random8(2U)){
        noise3d[1][tx][ty] = c;
        noise3d[1][(tx + 1U) % pWIDTH][ty] = c;
        noise3d[1][(tx + 2U) % pWIDTH][ty] = c;
      }
      else {
        noise3d[1][tx][ty] = c;
        noise3d[1][tx][(ty + 1U) % pHEIGHT] = c;
        noise3d[1][tx][(ty + 2U) % pHEIGHT] = c;
      }
    }
  }

  // перенос на следующий цикл
  for (uint8_t x = 0; x < pWIDTH; x++) {
      for (uint8_t y = 0; y < pHEIGHT; y++) {
          noise3d[0][x][y] = noise3d[1][x][y];
      }
  }
}

// ================= fx3: fire2020Routine2 =================

// ============= Огонь 2020 ===============
// (c) SottNick
//сильно по мотивам https://pastebin.com/RG0QGzfK
//Perlin noise fire procedure by Yaroslaw Turbin
//https://www.reddit.com/r/FastLED/comments/hgu16i/my_fire_effect_implementation_based_on_perlin/

#define SPARKLES_NUM  (pWIDTH / 8U) // не более чем  enlargedOBJECT_MAX_COUNT (pWIDTH * 2)
//float   trackingObjectPosX[SPARKLES_NUM]; // это для искорок. по идее должны быть uint8_t, но были только такие
//float   trackingObjectPosY[SPARKLES_NUM];
//uint8_t shiftHue[pHEIGHT];
//uint16_t ff_y, ff_z; используем для сдвига нойза переменные из общих
//uint8_t deltaValue;

void fire2020Routine2(){
  if (loadingFlag) {
    #if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
      if (selectedSettings){
        setModeSettings(1U+random8(100U), 195U+random8(40U));
      }
    #endif //#if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)

    loadingFlag = false;
    if (modes[currentMode].Scale > 100U) modes[currentMode].Scale = 100U; // чтобы не было проблем при прошивке без очистки памяти
    /*if (modes[currentMode].Scale == 100U)
      deltaValue = random8(9U);
    else
      deltaValue = modes[currentMode].Scale * 0.0899; // /100.0F * ((sizeof(firePalettes)/sizeof(TProgmemRGBPalette16 *))-0.01F))*/
    deltaValue = modes[currentMode].Scale * 0.0899;// /100.0F * ((sizeof(palette_arr) /sizeof(TProgmemRGBPalette16 *))-0.01F));
    if (deltaValue == 3U ||deltaValue == 4U)
      curPalette =  palette_arr[deltaValue]; // (uint8_t)(modes[currentMode].Scale/100.0F * ((sizeof(palette_arr) /sizeof(TProgmemRGBPalette16 *))-0.01F))];
    else
      curPalette = firePalettes[deltaValue]; // (uint8_t)(modes[currentMode].Scale/100.0F * ((sizeof(firePalettes)/sizeof(TProgmemRGBPalette16 *))-0.01F))];
    deltaValue = (((modes[currentMode].Scale - 1U) % 11U + 1U) << 4U) - 8U; // ширина языков пламени (масштаб шума Перлина)
    deltaHue = map(deltaValue, 8U, 168U, 8U, 84U); // высота языков пламени должна уменьшаться не так быстро, как ширина
    step = map(255U-deltaValue, 87U, 247U, 4U, 32U); // вероятность смещения искорки по оси ИКС
    for (uint8_t j = 0; j < pHEIGHT; j++) {
      shiftHue[j] = (pHEIGHT - 1 - j) * 255 / (pHEIGHT - 1); // init colorfade table
    }

    for (uint8_t i = 0; i < SPARKLES_NUM; i++) {
        trackingObjectPosY[i] = random8(pHEIGHT);
        trackingObjectPosX[i] = random8(pWIDTH);
    }
  }
  for (uint8_t i = 0; i < pWIDTH; i++) {
    for (uint8_t j = 0; j < pHEIGHT; j++) {
//if (modes[currentMode].Brightness & 0x01)
//      leds[XY(i,pHEIGHT-1U-j)] = ColorFromPalette(*curPalette, qsub8(inoise8(i * deltaValue, (j+ff_y+random8(2)) * deltaHue, ff_z), shiftHue[j]), 255U);
//else // немного сгладим картинку
      nblend(leds[XY(i,pHEIGHT-1U-j)], ColorFromPalette(*curPalette, qsub8(inoise8(i * deltaValue, (j+ff_y+random8(2)) * deltaHue, ff_z), shiftHue[j]), 255U), 160U);
    } 
  }

  //вставляем искорки из отдельного массива
  for (uint8_t i = 0; i < SPARKLES_NUM; i++) {
    //leds[XY(trackingObjectPosX[i],trackingObjectPosY[i])] += ColorFromPalette(*curPalette, random(156, 255));   //trackingObjectHue[i] 
    if (trackingObjectPosY[i] > 3U){
      leds[XY(trackingObjectPosX[i], trackingObjectPosY[i])] = leds[XY(trackingObjectPosX[i], 3U)];
      leds[XY(trackingObjectPosX[i], trackingObjectPosY[i])].fadeToBlackBy( trackingObjectPosY[i]*2U );
    }
    trackingObjectPosY[i]++;
    if (trackingObjectPosY[i] >= pHEIGHT){
      trackingObjectPosY[i] = random8(4U);
      trackingObjectPosX[i] = random8(pWIDTH);
    }
    if (!random8(step))
      trackingObjectPosX[i] = (pWIDTH + (uint8_t)trackingObjectPosX[i] + 1U - random8(3U)) % pWIDTH;
  }
  ff_y++;
  if (ff_y & 0x01)
    ff_z++;
}

// ================= fx3: attractRoutine =================

// ============= ЭФФЕКТ ПРИТЯЖЕНИЕ ===============
// https://github.com/pixelmatix/aurora/blob/master/PatternAttract.h
// Адаптация (c) SottNick

// используются переменные эффекта Стая. Без него работать не будет.
//#define ASTEROIDS_NUM 5U // количество шариков не должно превышать AVAILABLE_BOID_COUNT = 20U;

void attractRoutine() {
  if (loadingFlag)
  {
    #if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
      if (selectedSettings){
        uint8_t tmp = random8(8U);
        if (tmp > 3U) tmp++;
        setModeSettings(tmp*11U+3U+random8(9U), 180U+random8(56U));
      }
    #endif //#if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)

    loadingFlag = false;
    setCurrentPalette();

    enlargedObjectNUM = (modes[currentMode].Scale - 1U) % 11U + 1U;//(modes[currentMode].Scale - 1U) / 99.0 * (AVAILABLE_BOID_COUNT - 1U) + 1U;
    //if (enlargedObjectNUM > AVAILABLE_BOID_COUNT) enlargedObjectNUM = AVAILABLE_BOID_COUNT;
    

      for (uint8_t i = 0; i < enlargedObjectNUM; i++) {
            //boids[i] = Boid(random(pHEIGHT), 0);
            boids[i] = Boid(random8(pWIDTH), random8(pHEIGHT));//pWIDTH - 1, pHEIGHT - i);
            //boids[i].location.x = random8(pWIDTH);//CENTER_X_MINOR + (float)random8() / 50.;
            //boids[i].location.y = random8(pHEIGHT);//CENTER_Y_MINOR + (float)random8() / 50.;
            boids[i].mass = ((float)random8(33U, 134U)) / 100.; // random(0.1, 2); // сюда можно поставить регулятор разлёта. чем меньше число, тем дальше от центра будет вылет
            //boids[i].velocity.x = ((float) random(40, 50)) / 100.0;
            //boids[i].velocity.x = ((float) random(modes[currentMode].Speed, modes[currentMode].Scale+10)) / 200.0;
            //boids[i].velocity.x = ((float) random8(modes[currentMode].Scale+45, modes[currentMode].Scale+100)) / 500.0;
            boids[i].velocity.x = ((float) random8(46U, 100U)) / 500.0;
            if (random8(2U)) boids[i].velocity.x = -boids[i].velocity.x;
            boids[i].velocity.y = 0;
            boids[i].colorIndex = random8();//i * 32;
            //boids[i].maxspeed = 0.380 * modes[currentMode].Speed /63.5+0.380;
            //boids[i].maxforce = 0.015 * modes[currentMode].Speed /63.5+0.015;
      }
  } 
  dimAll(220);
  //FastLED.clear();

  PVector attractLocation = PVector(pWIDTH * 0.5, pHEIGHT * 0.5);
  //float attractMass = 10;
  //float attractG = .5;
  // перемножаем и получаем 5.

  for (uint8_t i = 0; i < enlargedObjectNUM; i++) 
  {
    Boid boid = boids[i];
    //Boid * boid = &boids[i];
    PVector force = attractLocation - boid.location;   // Calculate direction of force // и вкорячиваем сюда регулировку скорости
    float d = force.mag();                              // Distance between objects
    d = constrain(d, 5.0f, pHEIGHT*2.);                        // Limiting the distance to eliminate "extreme" results for very close or very far objects
    force.normalize();                                  // Normalize vector (distance doesn't matter here, we just want this vector for direction)
    float strength = (5. * boid.mass) / (d * d);      // Calculate gravitional force magnitude 5.=attractG*attractMass
    force *= strength;                                  // Get force vector --> magnitude * direction
    
    boid.applyForce(force);

    boid.update();
    drawPixelXYF(boid.location.x, boid.location.y, ColorFromPalette(*curPalette, boid.colorIndex + hue));

    boids[i] = boid;
  }
  EVERY_N_MILLIS(200) {
    hue++;
  }

}

// ================= fx3: smokeballsRoutine =================

//-------- Эффект Дымовые шашки ----------- aka "Детские сны"
// (c) Stepko
// https://editor.soulmatelights.com/gallery/505
// https://github.com/DmytroKorniienko/FireLamp_JeeUI/blob/master/src/effects.cpp

void smokeballsRoutine(){
  if (loadingFlag)
  {
    #if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
      if (selectedSettings){
        setModeSettings(random8(9U)*11U+3U+random8(9U), 1U+random8(255U));
      }
    #endif //#if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)

    loadingFlag = false;
    setCurrentPalette();
    
    enlargedObjectNUM = enlargedObjectNUM = (modes[currentMode].Scale - 1U) % 11U + 1U;
    speedfactor = fmap(modes[currentMode].Speed, 1., 255., .02, .1); // попробовал разные способы управления скоростью. Этот максимально приемлемый, хотя и сильно тупой.
    //randomSeed(millis());
    for (byte j = 0; j < enlargedObjectNUM; j++) {
      trackingObjectShift[j] =  random((pWIDTH * 10) - ((pWIDTH / 3) * 20)); // сумма trackingObjectState + trackingObjectShift не должна выскакивать за макс.Х
      //trackingObjectSpeedX[j] = EffectMath::randomf(5., (float)(16 * pWIDTH)); //random(50, 16 * pWIDTH) / random(1, 10);
      trackingObjectSpeedX[j] = (float)random(25, 80 * pWIDTH) / 5.;
      trackingObjectState[j] = random((pWIDTH / 2) * 10, (pWIDTH / 3) * 20);
      trackingObjectHue[j] = random8();//(9) * 28;
      trackingObjectPosX[j] = trackingObjectShift[j];
    }
  }
  
  //shiftUp();
  for (byte x = 0; x < pWIDTH; x++) {
    for (float y = (float)pHEIGHT; y > 0.; y-= speedfactor) {
      drawPixelXY(x, y, getPixColorXY(x, y - 1));
    }
  }
  
  //dimAll(240); фиксированное число - очень плохо, когда матрицы разной высоты // fadeToBlackBy(leds, NUM_LEDS, 10);
  fadeToBlackBy(leds, NUM_LEDS, 128U / pHEIGHT);
if (modes[currentMode].Speed & 0x01)
  blurScreen(20);
  for (byte j = 0; j < enlargedObjectNUM; j++) {
    trackingObjectPosX[j] = beatsin16((uint8_t)(trackingObjectSpeedX[j] * (speedfactor * 5.)), trackingObjectShift[j], trackingObjectState[j] + trackingObjectShift[j], trackingObjectHue[j]*256, trackingObjectHue[j]*8);
    drawPixelXYF(trackingObjectPosX[j] / 10., 0.05, ColorFromPalette(*curPalette, trackingObjectHue[j]));
  }

  EVERY_N_SECONDS(20){
    for (byte j = 0; j < enlargedObjectNUM; j++) {
      trackingObjectShift[j] += random(-20,20);
      trackingObjectHue[j] += 28;
    }
  }

  loadingFlag = random8() > 253U;
}

// ================= fx3: nexusReset =================

// ------------- Nexus --------------
// (c) kostyamat
// https://github.com/DmytroKorniienko/FireLamp_JeeUI/blob/master/src/effects.cpp

//#define enlargedOBJECT_MAX_COUNT            (pWIDTH * 2)          // максимальное количество червяков
//uint8_t enlargedObjectNUM;                                   // выбранное количество червяков
//float trackingObjectPosX[trackingOBJECT_MAX_COUNT]; // тут будет позиция головы 
//float trackingObjectPosY[trackingOBJECT_MAX_COUNT]; // тут будет позиция головы
//float trackingObjectSpeedX[trackingOBJECT_MAX_COUNT]; // тут будет скорость червяка
//uint8_t trackingObjectHue[trackingOBJECT_MAX_COUNT]; // тут будет цвет червяка
//uint8_t trackingObjectState[trackingOBJECT_MAX_COUNT]; тут будет направление червяка

void nexusReset(uint8_t i){
      trackingObjectHue[i] = random8();
      trackingObjectState[i] = random8(4);
      //trackingObjectSpeedX[i] = (255. + random8()) / 255.;
      trackingObjectSpeedX[i] = (float)random8(5,11) / 70 + speedfactor; // делаем частицам немного разное ускорение и сразу пересчитываем под общую скорость
        switch (trackingObjectState[i]) {
          case B01:
              trackingObjectPosY[i] = pHEIGHT;
              trackingObjectPosX[i] = random8(pWIDTH);
            break;
          case B00:
              trackingObjectPosY[i] = -1;
              trackingObjectPosX[i] = random8(pWIDTH);
            break;
          case B10:
              trackingObjectPosX[i] = pWIDTH;
              trackingObjectPosY[i] = random8(pHEIGHT);
            break;
          case B11:
              trackingObjectPosX[i] = -1;
              trackingObjectPosY[i] = random8(pHEIGHT);
            break;
        }
}

// ================= fx3: nexusRoutine =================

void nexusRoutine(){
  if (loadingFlag)
  {
    #if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
      if (selectedSettings){
        setModeSettings(random8(2U) ? 11U+random8(15U) : 26U+random8(55U), 1U+random8(161U));
      }
    #endif //#if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
    loadingFlag = false;
    speedfactor = fmap(modes[currentMode].Speed, 1, 255, 0.1, .33);//(float)modes[currentMode].Speed / 555.0f + 0.001f;
    
    enlargedObjectNUM = (modes[currentMode].Scale - 1U) / 99.0 * (enlargedOBJECT_MAX_COUNT - 1U) + 1U;
    if (enlargedObjectNUM > enlargedOBJECT_MAX_COUNT) enlargedObjectNUM = enlargedOBJECT_MAX_COUNT;
    for (uint8_t i = 0; i < enlargedObjectNUM; i++){
      trackingObjectPosX[i] = random8(pWIDTH);
      trackingObjectPosY[i] = random8(pHEIGHT);
      trackingObjectSpeedX[i] = (float)random8(5,11) / 70 + speedfactor; // делаем частицам немного разное ускорение и сразу пересчитываем под общую скорость
      trackingObjectHue[i] = random8();
      trackingObjectState[i] = random8(4);//     B00           // задаем направление
                                           // B10     B11
                                           //     B01
    }
    deltaValue = 255U - map(modes[currentMode].Speed, 1, 255, 11, 33);
    
  }
  dimAll(deltaValue);

  for (uint8_t i = 0; i < enlargedObjectNUM; i++){
        switch (trackingObjectState[i]) {
          case B01:
            trackingObjectPosY[i] -= trackingObjectSpeedX[i];
            if (trackingObjectPosY[i] <= -1)
              nexusReset(i);
            break;
          case B00:
            trackingObjectPosY[i] += trackingObjectSpeedX[i];
            if (trackingObjectPosY[i] >= pHEIGHT)
              nexusReset(i);
            break;
          case B10:
            trackingObjectPosX[i] -= trackingObjectSpeedX[i];
            if (trackingObjectPosX[i] <= -1)
              nexusReset(i);
            break;
          case B11:
            trackingObjectPosX[i] += trackingObjectSpeedX[i];
            if (trackingObjectPosX[i] >= pWIDTH)
              nexusReset(i);
            break;
        }
    drawPixelXYF(trackingObjectPosX[i], trackingObjectPosY[i],  CHSV(trackingObjectHue[i], 255U, 255));
  }
}

// ================= fx3: particlesUpdate2 =================

//-------- по мотивам Эффектов Particle System -------------------------
// https://github.com/fuse314/arduino-particle-sys
// https://github.com/giladaya/arduino-particle-sys
// https://www.youtube.com/watch?v=S6novCRlHV8&t=51s
//#include <ParticleSys.h>
//при попытке вытащить из этой библиотеки только минимально необходимое выяснилось, что там очередной (третий) вариант реализации субпиксельной графики.
//ну его нафиг. лучше будет повторить визуал имеющимися в прошивке средствами.

void particlesUpdate2(uint8_t i){
  //age
  trackingObjectState[i]--; //ttl // ещё и сюда надо speedfactor вкорячить. удачи там!

  //apply acceleration
  //trackingObjectSpeedX[i] = min((int)trackingObjectSpeedX[i]+ax, pWIDTH);
  //trackingObjectSpeedY[i] = min((int)trackingObjectSpeedY[i]+ay, pHEIGHT);

  //apply velocity
  trackingObjectPosX[i] += trackingObjectSpeedX[i];
  trackingObjectPosY[i] += trackingObjectSpeedY[i];
  if(trackingObjectState[i] == 0 || trackingObjectPosX[i] <= -1 || trackingObjectPosX[i] >= pWIDTH || trackingObjectPosY[i] <= -1 || trackingObjectPosY[i] >= pHEIGHT) 
    trackingObjectIsShift[i] = false;
}

// ================= fx3: starfield2Emit =================

// ============= ЭФФЕКТ ИСТОЧНИК ===============
// (c) SottNick
// выглядит как https://github.com/fuse314/arduino-particle-sys/blob/master/examples/StarfieldFastLED/StarfieldFastLED.ino

void starfield2Emit(uint8_t i){
  if (hue++ & 0x01)
    hue2++;//counter++;
  //source->update(g); хз зачем это было в оригинале - там только смерть source.isAlive высчитывается, вроде

  trackingObjectPosX[i] = pWIDTH * 0.5;//CENTER_X_MINOR;// * RENDERER_RESOLUTION; //  particle->x = source->x;
  trackingObjectPosY[i] = pHEIGHT * 0.5;//CENTER_Y_MINOR;// * RENDERER_RESOLUTION; //  // particle->y = source->y;

  //trackingObjectSpeedX[i] = ((float)random8()-127.)/512./0.25*speedfactor; // random(_hVar)-_constVel; // particle->vx
  trackingObjectSpeedX[i] = ((float)random8()-127.)/512.; // random(_hVar)-_constVel; // particle->vx
  //trackingObjectSpeedY[i] = SQRT_VARIANT((speedfactor*speedfactor+0.0001)-trackingObjectSpeedX[i]*trackingObjectSpeedX[i]); // SQRT_VARIANT(pow(_constVel,2)-pow(trackingObjectSpeedX[i],2)); // particle->vy зависит от particle->vx - не ошибка
  trackingObjectSpeedY[i] = SQRT_VARIANT(0.0626-trackingObjectSpeedX[i]*trackingObjectSpeedX[i]); // SQRT_VARIANT(pow(_constVel,2)-pow(trackingObjectSpeedX[i],2)); // particle->vy зависит от particle->vx - не ошибка
  if(random8(2U)) { trackingObjectSpeedY[i]=-trackingObjectSpeedY[i]; }
  trackingObjectState[i] = random8(50, 250); // random8(minLife, maxLife);// particle->ttl
  if (modes[currentMode].Speed & 0x01)
    trackingObjectHue[i] = hue2;// (counter/2)%255; // particle->hue
  else
    trackingObjectHue[i] = random8();
  trackingObjectIsShift[i] = true; // particle->isAlive
}

// ================= fx3: starfield2Routine =================

void starfield2Routine(){
  if (loadingFlag)
  {
    #if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
      if (selectedSettings){
        setModeSettings(25U+random8(76U), 185U + random8(30U)*2U + (random8(6U) ? 0U : 1U));
      }
    #endif //#if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)

    loadingFlag = false;
    //speedfactor = (float)modes[currentMode].Speed / 510.0f + 0.001f;    
    enlargedObjectNUM = (modes[currentMode].Scale - 1U) / 99.0 * (trackingOBJECT_MAX_COUNT - 1U) + 1U;
    if (enlargedObjectNUM > trackingOBJECT_MAX_COUNT) enlargedObjectNUM = trackingOBJECT_MAX_COUNT;
    //deltaValue = 1; // количество зарождающихся частиц за 1 цикл //perCycle = 1;
    deltaValue = enlargedObjectNUM / (SQRT_VARIANT(CENTER_X_MAJOR*CENTER_X_MAJOR + CENTER_Y_MAJOR*CENTER_Y_MAJOR) * 4U) + 1U; // 4 - это потому что за 1 цикл частица пролетает ровно четверть расстояния между 2мя соседними пикселями
    for(int i = 0; i<enlargedObjectNUM; i++)
      trackingObjectIsShift[i] = false; // particle->isAlive
  }
  step = deltaValue; //счётчик количества частиц в очереди на зарождение в этом цикле
  //renderer.fade(leds); = fadeToBlackBy(128); = dimAll(255-128)
  //dimAll(255-128/.25*speedfactor); ахах-ха. очередной эффект, к которому нужно будет "подобрать коэффициенты"
  dimAll(127);

  //go over particles and update matrix cells on the way
  for(int i = 0; i<enlargedObjectNUM; i++) {
    if (!trackingObjectIsShift[i] && step) {
      //emitter->emit(&particles[i], this->g);
      starfield2Emit(i);
      step--;
    }
    if (trackingObjectIsShift[i]){ // particle->isAlive
      //particles[i].update(this->g);
      particlesUpdate2(i);

      //generate RGB values for particle
      CRGB baseRGB = CHSV(trackingObjectHue[i], 255,255); // particles[i].hue

      //baseRGB.fadeToBlackBy(255-trackingObjectState[i]);
      baseRGB.nscale8(trackingObjectState[i]);//эквивалент
      drawPixelXYF(trackingObjectPosX[i], trackingObjectPosY[i], baseRGB);
    }
  }
}

// ================= fx3: sandRoutine =================

// ============= ЭФФЕКТ ЗВЁЗДНЫЕ ВОЙНЫ ===============
// (c) SottNick
/* эффект стрёмный. доделывать не стал
void starwarsEmit(uint8_t i) //particlesEmit(Particle_Abstract *particle, ParticleSysConfig *g)
{
    if (deltaHue++ & 0x01)
      if (hue++ & 0x01)
        hue2++;//counter++;
    trackingObjectPosX[i] = boids[1].location.x;
    trackingObjectPosY[i] = boids[1].location.y;

    float dx = boids[0].location.x - boids[1].location.x;
    float dy = boids[0].location.y - boids[1].location.y;
    float dxy = dx*dx+dy*dy;
    if (dxy != 0){
      dxy = SQRT_VARIANT(dxy) / 0.25; // 0.25 пикселя - расстояние, пролетаемое снарядом за 1 цикл
      trackingObjectSpeedX[i] = dx / dxy;
      trackingObjectSpeedY[i] = dy / dxy;
      trackingObjectState[i] = 60;//random8(20, 60); // random8(minLife, maxLife);// particle->ttl
      trackingObjectHue[i] = hue2;// (counter/2)%255; // particle->hue
      trackingObjectIsShift[i] = true; // particle->isAlive

      if (!trackingObjectIsShift[0U] && pcnt){
        trackingObjectPosX[0] = boids[0].location.x;
        trackingObjectPosY[0] = boids[0].location.y;
        trackingObjectSpeedX[0U] = (-4) * trackingObjectSpeedX[i];
        trackingObjectSpeedY[0U] = (-4) * trackingObjectSpeedY[i];
        trackingObjectState[0U] = 255;
        trackingObjectHue[0U] = hue;
        trackingObjectIsShift[0U] = true;
        pcnt--;
      }
    }
}

void starwarsRoutine(){
  if (loadingFlag)
  {
    loadingFlag = false;
    //speedfactor = (float)modes[currentMode].Speed / 510.0f + 0.001f;    
    deltaValue = 1; // количество зарождающихся частиц за 1 цикл //perCycle = 1;
    enlargedObjectNUM = (modes[currentMode].Scale - 1U) / 99.0 * (trackingOBJECT_MAX_COUNT - 1U) + 1U;
    if (enlargedObjectNUM > trackingOBJECT_MAX_COUNT) enlargedObjectNUM = trackingOBJECT_MAX_COUNT;
    for(int i = 0; i<enlargedObjectNUM; i++)
      trackingObjectIsShift[i] = false; // particle->isAlive

    boids[0].colorIndex = random8();
    boids[1].colorIndex = boids[0].colorIndex + 127U;

    trackingObjectShift[4] = pWIDTH / 8;
    trackingObjectShift[5] = pHEIGHT / 8;
    trackingObjectShift[0] = 255./(pWIDTH-1.-trackingObjectShift[4]-trackingObjectShift[4]);
    trackingObjectShift[1] = 255./(pHEIGHT-1.-trackingObjectShift[5]-trackingObjectShift[5]);
    trackingObjectShift[6] = pWIDTH / 4;
    trackingObjectShift[7] = pHEIGHT / 4;
    trackingObjectShift[2] = 255./(pWIDTH-1.-trackingObjectShift[6]-trackingObjectShift[6]);// ((pWIDTH>10)?9.:5.));
    trackingObjectShift[3] = 255./(pHEIGHT-1.-trackingObjectShift[7]-trackingObjectShift[7]);//- ((pHEIGHT>10)?9.:5.));
    
  }
  
  //boids[0].location.x = 2 + sin8( millis() / 10) / 22.;
  //boids[0].location.y = 2 + cos8( millis() / 10) / 22.;
  boids[0].location.x = trackingObjectShift[4] + sin8( millis() / 10) / trackingObjectShift[0];// / 22;
  boids[0].location.y = trackingObjectShift[5] + cos8( millis() / 10) / trackingObjectShift[1];// / 22;  
  //boids[1].location.x = 4 + sin8( millis() / 46) / 32.;
  //boids[1].location.y = 4 + cos8( millis() / 15) / 32.;
  boids[1].location.x = trackingObjectShift[6] + sin8( millis() / 46) / trackingObjectShift[2];// / 32;
  boids[1].location.y = trackingObjectShift[7] + cos8( millis() / 15) / trackingObjectShift[3];// / 32;
    
  //step = deltaValue; //счётчик количества частиц в очереди на зарождение в этом цикле
  step = random(2U);
  
  pcnt = 1U;
if (modes[currentMode].Speed & 0x01)
  dimAll(127);
else FastLED.clear();    

  //go over particles and update matrix cells on the way
  for(int i = 0; i<enlargedObjectNUM; i++) {
    if (i>0U && !trackingObjectIsShift[i] && step) {
      //emitter->emit(&particles[i], this->g);
      starwarsEmit(i);
      step--;
    }
    if (trackingObjectIsShift[i]){ // particle->isAlive
      //particles[i].update(this->g);
      particlesUpdate2(i);

      //generate RGB values for particle
      CRGB baseRGB = CHSV(trackingObjectHue[i], 255,255); // particles[i].hue

      //baseRGB.fadeToBlackBy(255-trackingObjectState[i]);
      baseRGB.nscale8(trackingObjectState[i]);//эквивалент
      drawPixelXYF(trackingObjectPosX[i], trackingObjectPosY[i], baseRGB);
    }
  }
  drawPixelXYF(boids[0].location.x, boids[0].location.y, CHSV(boids[0].colorIndex, 160U, 255U));
  drawPixelXYF(boids[1].location.x, boids[1].location.y, CHSV(boids[1].colorIndex, 160U, 255U));
}
*/

// ============= ЭФФЕКТ ИСТОЧНИКИ ===============
// (c) SottNick
/* тоже такое себе зрелище
void fountainsDrift(uint8_t j){
  //float shift = random8()
  boids[j].location.x += boids[j].velocity.x;
  boids[j].location.y += boids[j].velocity.y;
  if (boids[j].location.x + boids[j].velocity.x < 0){
    //boids[j].location.x = pWIDTH - 1 + boids[j].location.x;
    boids[j].location.x = -boids[j].location.x;
    boids[j].velocity.x = -boids[j].velocity.x;
  }
  if (boids[j].location.x > pWIDTH - 1){
    //boids[j].location.x = boids[j].location.x + 1 - pWIDTH;
    boids[j].location.x = pWIDTH + pWIDTH - 2 - boids[j].location.x;
    boids[j].velocity.x = -boids[j].velocity.x;
  }
  if (boids[j].location.y < 0){
    //boids[j].location.y = pHEIGHT - 1 + boids[j].location.y;
    boids[j].location.y = -boids[j].location.y;
    boids[j].velocity.y = -boids[j].velocity.y;
  }
  if (boids[j].location.y > pHEIGHT - 1){
    //boids[j].location.y = boids[j].location.y + 1 - pHEIGHT;
    boids[j].location.y = pHEIGHT + pHEIGHT - 2 - boids[j].location.y;
    boids[j].velocity.y = -boids[j].velocity.y;
  }
}

void fountainsEmit(uint8_t i){
  if (hue++ & 0x01)
    hue2++;//counter++;

  uint8_t j = random8(enlargedObjectNUM);
  fountainsDrift(j);
  trackingObjectPosX[i] = boids[j].location.x;
  trackingObjectPosY[i] = boids[j].location.y;

  trackingObjectSpeedX[i] = ((float)random8()-127.)/512.; // random(_hVar)-_constVel; // particle->vx
  trackingObjectSpeedY[i] = SQRT_VARIANT(0.0626-trackingObjectSpeedX[i]*trackingObjectSpeedX[i]); // SQRT_VARIANT(pow(_constVel,2)-pow(trackingObjectSpeedX[i],2)); // particle->vy зависит от particle->vx - не ошибка
  if(random8(2U)) { trackingObjectSpeedY[i]=-trackingObjectSpeedY[i]; }
  trackingObjectState[i] = random8(50, 250); // random8(minLife, maxLife);// particle->ttl
  if (modes[currentMode].Speed & 0x01)
    trackingObjectHue[i] = hue2;// (counter/2)%255; // particle->hue
  else
    trackingObjectHue[i] = boids[j].colorIndex;//random8();
  trackingObjectIsShift[i] = true; // particle->isAlive
}

void fountainsRoutine(){
  if (loadingFlag)
  {
    loadingFlag = false;
    enlargedObjectNUM = (modes[currentMode].Scale - 1U) / 99.0 * (AVAILABLE_BOID_COUNT - 1U) + 1U;
    if (enlargedObjectNUM > AVAILABLE_BOID_COUNT) enlargedObjectNUM = AVAILABLE_BOID_COUNT;
    
    //deltaValue = 10; // количество зарождающихся частиц за 1 цикл
    deltaValue = trackingOBJECT_MAX_COUNT / (SQRT_VARIANT(CENTER_X_MAJOR*CENTER_X_MAJOR + CENTER_Y_MAJOR*CENTER_Y_MAJOR) * 4U) + 1U; // 4 - это потому что за 1 цикл частица пролетает ровно четверть расстояния между 2мя соседними пикселями

    for(int i = 0; i<trackingOBJECT_MAX_COUNT; i++)
      trackingObjectIsShift[i] = false;
    
    for(int j = 0; j<enlargedObjectNUM; j++){
      boids[j] = Boid(random8(pWIDTH), random8(pHEIGHT));
      //boids[j].location.x = random8(pWIDTH);
      //boids[j].location.y = random8(pHEIGHT);
      boids[j].velocity.x = ((float)random8()-127.)/512.; 
      boids[j].velocity.y = SQRT_VARIANT(0.0626-boids[j].velocity.x*boids[j].velocity.x) /  8.; // скорость источников в восемь раз ниже, чем скорость частиц
      boids[j].velocity.x                                                        /= 8.; // скорость источников в восемь раз ниже, чем скорость частиц
      if(random8(2U)) 
        boids[j].velocity.y = -boids[j].velocity.y;
      boids[j].colorIndex = random8();
    }
  }
  step = deltaValue; //счётчик количества частиц в очереди на зарождение в этом цикле
  dimAll(127);

  //go over particles and update matrix cells on the way
  for(int i = 0; i<trackingOBJECT_MAX_COUNT; i++) {
    if (!trackingObjectIsShift[i] && step) {
      //emitter->emit(&particles[i], this->g);
      fountainsEmit(i);
      step--;
    }
    if (trackingObjectIsShift[i]){ // particle->isAlive
      //particles[i].update(this->g);
      particlesUpdate2(i);

      //generate RGB values for particle
      CRGB baseRGB = CHSV(trackingObjectHue[i], 255,255); // particles[i].hue

      //baseRGB.fadeToBlackBy(255-trackingObjectState[i]);
      baseRGB.nscale8(trackingObjectState[i]);//эквивалент
      drawPixelXYF(trackingObjectPosX[i], trackingObjectPosY[i], baseRGB);
    }
  }
}
*/

// ============= Эффект Цветные драже ===============
// (c) SottNick
//по мотивам визуала эффекта by Yaroslaw Turbin 14.12.2020
//https://vk.com/ldirko программный код которого он запретил брать

void sandRoutine(){
  if (loadingFlag) {
    #if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
      if (selectedSettings){
        setModeSettings(1U+random8(100U) , 140U+random8(100U));
      }
    #endif //#if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)

    loadingFlag = false;
    //setCurrentPalette();
    pcnt = 0U;// = pHEIGHT;
  }
  
  // если насыпалось уже достаточно, бахаем рандомные песчинки
  uint8_t temp = map8(random8(), modes[currentMode].Scale * 2.55, 255U);
  if (pcnt >= map8(temp, 2U, pHEIGHT - 3U)){
    //temp = 255U - temp + 2;
    //if (temp < 2) temp = 255;
    temp = pHEIGHT + 1U - pcnt;
    if (!random8(4U)) // иногда песка осыпается до половины разом
      if (random8(2U))
        temp = 2U;
      else
        temp = 3U;
    //for (uint16_t i = 0U; i < NUM_LEDS; i++)
    for (uint8_t y = 0; y < pcnt; y++)
      for (uint8_t x = 0; x < pWIDTH; x++)
        if (!random8(temp))
          leds[XY(x,y)] = 0;
  }

  pcnt = 0U;
  // осыпаем всё, что есть на экране
  for (uint8_t y = 1; y < pHEIGHT; y++)
    for (uint8_t x = 0; x < pWIDTH; x++)
      if (leds[XY(x,y)])                                                           // проверяем для каждой песчинки
        if (!leds[XY(x,y-1)]){                                                     // если под нами пусто, просто падаем
          leds[XY(x,y-1)] = leds[XY(x,y)];
          leds[XY(x,y)] = 0;
        }
        else if (x>0U && !leds[XY(x-1,y-1)] && x<pWIDTH-1 && !leds[XY(x+1,y-1)]){   // если под нами пик
          if (random8(2U))
            leds[XY(x-1,y-1)] = leds[XY(x,y)];
          else
            leds[XY(x-1,y-1)] = leds[XY(x,y)];
          leds[XY(x,y)] = 0;
          pcnt = y-1;
        }
        else if (x>0U && !leds[XY(x-1,y-1)]){                                      // если под нами склон налево
          leds[XY(x-1,y-1)] = leds[XY(x,y)];
          leds[XY(x,y)] = 0;
          pcnt = y-1;
        }
        else if (x<pWIDTH-1 && !leds[XY(x+1,y-1)]){                                 // если под нами склон направо
          leds[XY(x+1,y-1)] = leds[XY(x,y)];
          leds[XY(x,y)] = 0;
          pcnt = y-1;
        }
        else                                                                       // если под нами плато
          pcnt = y;
      
  // эмиттер новых песчинок
  if (!leds[XY(CENTER_X_MINOR,pHEIGHT-2)] && !leds[XY(CENTER_X_MAJOR,pHEIGHT-2)] && !random8(3)){
    temp = random8(2) ? CENTER_X_MINOR : CENTER_X_MAJOR;
    leds[XY(temp,pHEIGHT-1)] = CHSV(random8(), 255U, 255U);
  }
}

// ================= fx3: LeapersRestart_leaper =================


// ------------------------------ ЭФФЕКТ ПРЫГУНЫ ----------------------
// взято откуда-то by @obliterator
// https://github.com/DmytroKorniienko/FireLamp_JeeUI/blob/templ/src/effects.cpp

//Leaper leapers[20];
//вместо класса Leaper будем повторно использовать переменные из эффекта мячики и мотыльки
//float x, y; будет:
//float trackingObjectPosX[enlargedOBJECT_MAX_COUNT];
//float trackingObjectPosY[enlargedOBJECT_MAX_COUNT];
//float xd, yd; будет:
////float trackingObjectSpeedX[enlargedOBJECT_MAX_COUNT];                   // As time goes on the impact velocity will change, so make an array to store those values
////float trackingObjectSpeedY[enlargedOBJECT_MAX_COUNT];                       // Coefficient of Restitution (bounce damping)
//CHSV color; будет:
////uint8_t trackingObjectHue[enlargedOBJECT_MAX_COUNT];

void LeapersRestart_leaper(uint8_t l) {
  // leap up and to the side with some random component
  trackingObjectSpeedX[l] = (1 * (float)random8(1, 100) / 100);
  trackingObjectSpeedY[l] = (2 * (float)random8(1, 100) / 100);

  // for variety, sometimes go 50% faster
  if (random8() < 12) {
    trackingObjectSpeedX[l] += trackingObjectSpeedX[l] * 0.5;
    trackingObjectSpeedY[l] += trackingObjectSpeedY[l] * 0.5;
  }

  // leap towards the centre of the screen
  if (trackingObjectPosX[l] > (pWIDTH / 2)) {
    trackingObjectSpeedX[l] = -trackingObjectSpeedX[l];
  }
}

// ================= fx3: LeapersMove_leaper =================

void LeapersMove_leaper(uint8_t l) {
#define GRAVITY            0.06
#define SETTLED_THRESHOLD  0.1
#define WALL_FRICTION      0.95
#define WIND               0.95    // wind resistance

  trackingObjectPosX[l] += trackingObjectSpeedX[l];
  trackingObjectPosY[l] += trackingObjectSpeedY[l];

  // bounce off the floor and ceiling?
  if (trackingObjectPosY[l] < 0 || trackingObjectPosY[l] > pHEIGHT - 1) {
    trackingObjectSpeedY[l] = (-trackingObjectSpeedY[l] * WALL_FRICTION);
    trackingObjectSpeedX[l] = ( trackingObjectSpeedX[l] * WALL_FRICTION);
    trackingObjectPosY[l] += trackingObjectSpeedY[l];
    if (trackingObjectPosY[l] < 0) 
      trackingObjectPosY[l] = 0; // settled on the floor?
    if (trackingObjectPosY[l] <= SETTLED_THRESHOLD && fabs(trackingObjectSpeedY[l]) <= SETTLED_THRESHOLD) {
      LeapersRestart_leaper(l);
    }
  }

  // bounce off the sides of the screen?
  if (trackingObjectPosX[l] <= 0 || trackingObjectPosX[l] >= pWIDTH - 1) {
    trackingObjectSpeedX[l] = (-trackingObjectSpeedX[l] * WALL_FRICTION);
    if (trackingObjectPosX[l] <= 0) {
      //trackingObjectPosX[l] = trackingObjectSpeedX[l]; // the bug?
      trackingObjectPosX[l] = -trackingObjectPosX[l];
    } else {
      //trackingObjectPosX[l] = pWIDTH - 1 - trackingObjectSpeedX[l]; // the bug?
      trackingObjectPosX[l] = pWIDTH + pWIDTH - 2 - trackingObjectPosX[l];
    }
  }

  trackingObjectSpeedY[l] -= GRAVITY;
  trackingObjectSpeedX[l] *= WIND;
  trackingObjectSpeedY[l] *= WIND;
}

// ================= fx3: magmaRoutine =================


// ============= Эффект Магма ===============
// (c) SottNick
// берём эффекты Огонь 2020 и Прыгуны:
// хуяк-хуяк - и в продакшен!

void magmaRoutine(){
  //unsigned num = map(scale, 0U, 255U, 6U, sizeof(boids) / sizeof(*boids));
  if (loadingFlag)
  {
    #if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
      if (selectedSettings){
        //палитры 0,1,5,6,7
        uint8_t tmp = random8(6U);
        if (tmp>1U) tmp+=3U;
        setModeSettings(tmp*11U+2U+random8(7U) , 185U+random8(48U));
      }
    #endif //#if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)

    loadingFlag = false;
    //setCurrentPalette();    
    deltaValue = modes[currentMode].Scale * 0.0899;// /100.0F * ((sizeof(palette_arr) /sizeof(TProgmemRGBPalette16 *))-0.01F));
    if (deltaValue == 3U ||deltaValue == 4U)
      curPalette =  palette_arr[deltaValue]; // (uint8_t)(modes[currentMode].Scale/100.0F * ((sizeof(palette_arr) /sizeof(TProgmemRGBPalette16 *))-0.01F))];
    else
      curPalette = firePalettes[deltaValue]; // (uint8_t)(modes[currentMode].Scale/100.0F * ((sizeof(firePalettes)/sizeof(TProgmemRGBPalette16 *))-0.01F))];
    //deltaValue = (((modes[currentMode].Scale - 1U) % 11U + 1U) << 4U) - 8U; // ширина языков пламени (масштаб шума Перлина)
    deltaValue = 12U;
    deltaHue = 10U;// map(deltaValue, 8U, 168U, 8U, 84U); // высота языков пламени должна уменьшаться не так быстро, как ширина
    //step = map(255U-deltaValue, 87U, 247U, 4U, 32U); // вероятность смещения искорки по оси ИКС
    for (uint8_t j = 0; j < pHEIGHT; j++) {
      shiftHue[j] = (pHEIGHT - 1 - j) * 255 / (pHEIGHT - 1); // init colorfade table
    }
    
    //FastLED.clear();
    //enlargedObjectNUM = (modes[currentMode].Scale - 1U) / 99.0 * (enlargedOBJECT_MAX_COUNT - 1U) + 1U;
    enlargedObjectNUM = (modes[currentMode].Scale - 1U) % 11U / 10.0 * (enlargedOBJECT_MAX_COUNT - 1U) + 1U;
    if (enlargedObjectNUM > enlargedOBJECT_MAX_COUNT) enlargedObjectNUM = enlargedOBJECT_MAX_COUNT;
    //if (enlargedObjectNUM < 2U) enlargedObjectNUM = 2U;

    for (uint8_t i = 0 ; i < enlargedObjectNUM ; i++) {
      trackingObjectPosX[i] = random8(pWIDTH);
      trackingObjectPosY[i] = random8(pHEIGHT);

      //curr->color = CHSV(random(1U, 255U), 255U, 255U);
      trackingObjectHue[i] = 50U;random8();
    }
  }

  //myLamp.dimAll(0); накой хрен делать затухание на 100%?
  //FastLED.clear();
  //dimAll(255U - modes[currentMode].Scale * 2);
  //dimAll(255U - 44U * 2);
  dimAll(181);

  for (uint8_t i = 0; i < pWIDTH; i++) {
    for (uint8_t j = 0; j < pHEIGHT; j++) {
      //leds[XY(i,pHEIGHT-1U-j)] = ColorFromPalette(*curPalette, qsub8(inoise8(i * deltaValue, (j+ff_y+random8(2)) * deltaHue, ff_z), shiftHue[j]), 255U);
      drawPixelXYF(i,pHEIGHT-1U-j,ColorFromPalette(*curPalette, qsub8(inoise8(i * deltaValue, (j+ff_y+random8(2)) * deltaHue, ff_z), shiftHue[j]), 255U));
    } 
  }

  for (uint8_t i = 0; i < enlargedObjectNUM; i++) {
    LeapersMove_leaper(i);
    //drawPixelXYF(trackingObjectPosX[i], trackingObjectPosY[i], CHSV(trackingObjectHue[i], 255U, 255U));
    if (trackingObjectPosY[i] >= pHEIGHT/4U)
      drawPixelXYF(trackingObjectPosX[i], trackingObjectPosY[i], ColorFromPalette(*curPalette, trackingObjectHue[i]));
  };

  //blurScreen(20);
  ff_y++;
  if (ff_y & 0x01)
    ff_z++;
  
}

// ================= fx3: Fire2021Routine =================


// ============= Эффект Огонь 2021 ===============
// (c) SottNick
// На основе алгоритма https://editor.soulmatelights.com/gallery/546-fire
// by Stepko

#define FIXED_SCALE_FOR_Y 4U // менять нельзя. корректировка скорости ff_x =... подогнана под него

void Fire2021Routine(){
  if (loadingFlag){ 
    #if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)
      if (selectedSettings){
        uint8_t tmp = 1U+random8(89U); // пропускаем белую палитру
        if (tmp > 44U) tmp += 11U;
        setModeSettings(tmp, 42U+random8(155U));
      }
    #endif //#if defined(USE_RANDOM_SETS_IN_APP) || defined(RANDOM_SETTINGS_IN_CYCLE_MODE)

    loadingFlag = false;
    if (modes[currentMode].Scale > 100U) modes[currentMode].Scale = 100U; // чтобы не было проблем при прошивке без очистки памяти
    deltaValue = modes[currentMode].Scale * 0.0899;// /100.0F * ((sizeof(palette_arr) /sizeof(TProgmemRGBPalette16 *))-0.01F));
    if (deltaValue == 3U ||deltaValue == 4U)
      curPalette =  palette_arr[deltaValue]; // (uint8_t)(modes[currentMode].Scale/100.0F * ((sizeof(palette_arr) /sizeof(TProgmemRGBPalette16 *))-0.01F))];
    else
      curPalette = firePalettes[deltaValue]; // (uint8_t)(modes[currentMode].Scale/100.0F * ((sizeof(firePalettes)/sizeof(TProgmemRGBPalette16 *))-0.01F))];
    deltaValue = (modes[currentMode].Scale - 1U) % 11U + 1U;
    if (modes[currentMode].Speed & 0x01){
      ff_x = modes[currentMode].Speed;
      deltaHue2 = FIXED_SCALE_FOR_Y;
    }
    else{
      if (deltaValue > FIXED_SCALE_FOR_Y)
        speedfactor = .4 * (deltaValue - FIXED_SCALE_FOR_Y) + FIXED_SCALE_FOR_Y;
      else
        speedfactor = deltaValue;
      ff_x = round(modes[currentMode].Speed*64./(0.1686*speedfactor*speedfactor*speedfactor - 1.162*speedfactor*speedfactor + 3.6694*speedfactor + 56.394)); // Ааааа! это тупо подбор коррекции. очень приблизитеьный
      deltaHue2 = deltaValue;
    }
    if (ff_x > 255U) 
      ff_x = 255U;
    if (ff_x == 0U) 
      ff_x = 1U;
    step = map(ff_x * ff_x, 1U, 65025U, (deltaHue2-1U)/2U+1U, deltaHue2 * 18U + 44);
    pcnt = map(step, 1U, 255U, 20U, 128U); // nblend 3th param
    deltaValue = 0.7 * deltaValue * deltaValue + 31.3; // ширина языков пламени (масштаб шума Перлина)
    deltaHue2 = 0.7 * deltaHue2 * deltaHue2 + 31.3; // высота языков пламени (масштаб шума Перлина)
  }
  
  ff_y += step; //static uint32_t t += speed;
  for (byte x = 0; x < pWIDTH; x++) {
    for (byte y = 0; y < pHEIGHT; y++) {
      int16_t Bri = inoise8(x * deltaValue, (y * deltaHue2) - ff_y, ff_z) - (y * (255 / pHEIGHT));
      byte Col = Bri;//inoise8(x * deltaValue, (y * deltaValue) - ff_y, ff_z) - (y * (255 / pHEIGHT));
      if (Bri < 0) 
        Bri = 0; 
      if (Bri != 0) 
        Bri = 256 - (Bri * 0.2);
      //leds[XY(x, y)] = ColorFromPalette(*curPalette, Col, Bri);
      nblend(leds[XY(x, y)], ColorFromPalette(*curPalette, Col, Bri), pcnt);
    }
  }
  if (!random8())
    ff_z++;
}

// ---- макросы, объявленные в этом файле (снимаем, чтобы не текли в другие .ino) ----
#undef FIXED_SCALE_FOR_Y
#undef GRAVITY
#undef MODEL_BORDER
#undef MODEL_HEIGHT
#undef MODEL_WIDTH
#undef NUM_LAYERS
#undef NUM_SPARKS
#undef PIXEL_X_OFFSET
#undef PIXEL_Y_OFFSET
#undef SETTLED_THRESHOLD
#undef SPARK
#undef SPARKLES_NUM
#undef WALL_FRICTION
#undef WIND
#undef WU_WEIGHT
#undef bballsGRAVITY
#undef bballsH0
#undef e_bnc_SIDEJUMP
#undef e_sns_DENSE
