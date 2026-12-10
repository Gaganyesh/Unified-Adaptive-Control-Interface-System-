#pragma once

#include <Arduino.h>
#include "settings.h"
#include <Adafruit_NeoPixel.h>

// ==========================================
// KIRA LED CONFIGURATION
// ==========================================

#define LED_PIN          37
#define NUM_LEDS         26
#define LED_BRIGHTNESS   10

#define LED_MIN_BRIGHTNESS  5
#define LED_MAX_BRIGHTNESS  50
#define LED_BRIGHTNESS_STEP 5

#define WARM_R 255
#define WARM_G 180
#define WARM_B 100

static Adafruit_NeoPixel strip(
  NUM_LEDS,
  LED_PIN,
  NEO_GRB + NEO_KHZ800
);

// ==========================================
// RGB EFFECTS
// ==========================================

enum LEDEffect : uint8_t {
  LED_STATIC = 0,
  LED_RAINBOW,
  LED_WAVE,
  LED_BREATHING,
  LED_CYCLE,
  LED_COMET,
  LED_EFFECT_COUNT
};

enum LEDSpeed : uint8_t {
  LED_SLOW = 0,
  LED_MEDIUM,
  LED_FAST
};

static const char* const ledEffectNames[] = {
  "STATIC",
  "RAINBOW",
  "WAVE",
  "BREATHING",
  "CYCLE",
  "COMET"
};

static const char* const ledVariantNames[][3] = {
  {"STATIC", "STATIC", "STATIC"},
  {"FORWARD", "REVERSE", "PULSE"},
  {"SMOOTH", "OPPOSING", "CENTRE OUT"},
  {"COLOUR", "MULTICOLOUR", "RAINBOW"},
  {"SPECTRUM", "RANDOM FADE", "SWITCH"},
  {"SINGLE", "DUAL", "BOUNCE"}
};

static const char* const ledSpeedNames[] = {
  "SLOW", "MEDIUM", "FAST"
};

// ==========================================
// USER LED STATE
// ==========================================

static bool ledEnabled = true;

static uint8_t ledBrightness = LED_BRIGHTNESS;

static uint8_t ledRed   = WARM_R;
static uint8_t ledGreen = WARM_G;
static uint8_t ledBlue  = WARM_B;

static uint8_t ledEffect  = LED_STATIC;
static uint8_t ledVariant = 0;
static uint8_t ledSpeed   = LED_MEDIUM;

// ==========================================
// AUTOMATIC LED STATE
// ==========================================

static bool ledSuspended = false;
static bool ledReady = false;

static bool lowBattery = false;
static bool chargingEstimate = false;

static int ledBatteryPercent = -1;

static uint32_t blinkStart = 0;
static bool blinking = false;
static uint8_t blinkMode = 0;

static float trendVoltage = 0;
static uint32_t trendTime = 0;
static bool trendReady = false;

static uint8_t risingWindows = 0;
static uint8_t flatWindows = 0;

static uint32_t lastFrame = 0;
static bool ledDirty = true;

static bool timerAlert = false;
static uint32_t timerAlertStart = 0;

// ==========================================
// ANIMATION STATE
// ==========================================

#define LED_FRAME_INTERVAL 30UL

static uint32_t effectStart = 0;

static uint32_t randomCycleIndex = UINT32_MAX;

static uint16_t randomHueFrom = 0;
static uint16_t randomHueTo = 32768;

// ==========================================
// COLOUR HELPERS
// ==========================================

inline uint32_t LEDScaled(
  uint8_t r,
  uint8_t g,
  uint8_t b,
  uint8_t level
) {
  return strip.Color(
    (r * level + 127) / 255,
    (g * level + 127) / 255,
    (b * level + 127) / 255
  );
}

inline uint32_t LEDHSV(
  uint16_t hue,
  uint8_t saturation,
  uint8_t brightness
) {
  return strip.ColorHSV(
    hue,
    saturation,
    brightness
  );
}

inline uint8_t LEDScaleLevel(
  uint8_t brightness,
  uint8_t amount
) {
  return ((uint16_t)brightness * amount + 127) / 255;
}

inline uint32_t LEDAnimationTime(uint32_t now) {

  uint32_t elapsed = now - effectStart;

  switch (ledSpeed) {
    case LED_SLOW:
      return elapsed / 2;

    case LED_FAST:
      return elapsed * 2UL;

    default:
      return elapsed;
  }
}

// Smooth brightness wave: 0 to 255.

inline uint8_t LEDPulse(
  uint32_t time,
  uint32_t period
) {
  float phase =
    (float)(time % period) / period;

  float value =
    (1.0f - cosf(phase * 6.2831853f)) * 0.5f;

  return (uint8_t)(value * 255.0f + 0.5f);
}

inline void LEDResetAnimation() {

  effectStart = millis();

  randomCycleIndex = UINT32_MAX;

  randomHueFrom = 0;
  randomHueTo = 32768;

  ledDirty = true;
}

// ==========================================
// EFFECT 1: RAINBOW
// ==========================================

inline void LEDRenderRainbow(uint32_t t) {

  uint16_t offset = (uint16_t)(t * 12UL);

  uint8_t brightness = ledBrightness;

  if (ledVariant == 2) {

    uint8_t pulse = LEDPulse(t, 3000);

    brightness = LEDScaleLevel(
      ledBrightness,
      40 + ((uint16_t)pulse * 215 / 255)
    );
  }

  for (int i = 0; i < NUM_LEDS; ++i) {

    uint16_t position =
      (uint32_t)i * 65536UL / NUM_LEDS;

    uint16_t hue;

    if (ledVariant == 1)
      hue = position - offset;
    else
      hue = position + offset;

    strip.setPixelColor(
      i,
      LEDHSV(hue, 255, brightness)
    );
  }
}

// ==========================================
// EFFECT 2: RGB WAVE
// ==========================================

inline void LEDRenderWave(uint32_t t) {

  uint16_t offset = (uint16_t)(t * 15UL);

  for (int i = 0; i < NUM_LEDS; ++i) {

    float position;

    if (ledVariant == 2) {

      // Symmetrical wave from the centre.
      position = fabsf(
        i - (NUM_LEDS - 1) / 2.0f
      );

    } else {

      position = i;
    }

    uint16_t hue =
      (uint16_t)(position * 2500.0f) + offset;

    uint32_t phase =
      t + (uint32_t)(position * 140.0f);

    if (ledVariant == 1 && i >= NUM_LEDS / 2) {

      hue = (uint16_t)(
        position * 2500.0f
      ) - offset;

      phase = t +
        (uint32_t)((NUM_LEDS - 1 - i) * 140);
    }

    uint8_t wave = LEDPulse(phase, 2200);

    uint8_t level = LEDScaleLevel(
      ledBrightness,
      25 + ((uint16_t)wave * 230 / 255)
    );

    strip.setPixelColor(
      i,
      LEDHSV(hue, 255, level)
    );
  }
}

// ==========================================
// EFFECT 3: BREATHING
// ==========================================

inline void LEDRenderBreathing(uint32_t t) {

  uint8_t pulse = LEDPulse(t, 4000);

  uint8_t level =
    LEDScaleLevel(ledBrightness, pulse);

  if (ledVariant == 0) {

    // User-selected static colour.
    strip.fill(
      LEDScaled(
        ledRed,
        ledGreen,
        ledBlue,
        level
      )
    );

  } else if (ledVariant == 1) {

    // New spectrum colour every breath.
    uint16_t hue =
      (uint16_t)((t / 4000UL) * 15013UL);

    strip.fill(
      LEDHSV(hue, 255, level)
    );

  } else {

    // Entire rainbow breathes together.
    uint16_t offset =
      (uint16_t)(t * 8UL);

    for (int i = 0; i < NUM_LEDS; ++i) {

      uint16_t hue = offset +
        (uint32_t)i * 65536UL / NUM_LEDS;

      strip.setPixelColor(
        i,
        LEDHSV(hue, 255, level)
      );
    }
  }
}

// ==========================================
// EFFECT 4: COLOUR CYCLE
// ==========================================

inline void LEDRenderCycle(uint32_t t) {

  uint16_t hue = 0;

  if (ledVariant == 0) {

    // Continuous smooth spectrum.
    hue = (uint16_t)(t * 8UL);

  } else if (ledVariant == 1) {

    // Smooth transition between random hues.
    uint32_t cycle = t / 3000UL;

    if (cycle != randomCycleIndex) {

      randomCycleIndex = cycle;

      randomHueFrom = randomHueTo;

      randomHueTo =
        (uint16_t)random(0L, 65536L);
    }

    uint32_t progress = t % 3000UL;

    // Interpolate using the shortest hue path.
    int32_t delta =
      (int32_t)randomHueTo - randomHueFrom;

    if (delta > 32767)
      delta -= 65536;

    if (delta < -32768)
      delta += 65536;

    hue = (uint16_t)(
      (int32_t)randomHueFrom +
      delta * (int32_t)progress / 3000
    );

  } else {

    // Distinct colour every 900 ms.
    hue = (uint16_t)(
      (t / 900UL) * 17011UL
    );
  }

  strip.fill(
    LEDHSV(hue, 255, ledBrightness)
  );
}

// ==========================================
// EFFECT 5: COMET
// ==========================================

inline void LEDDrawComet(
  int head,
  int direction,
  uint16_t hue,
  bool wrap
) {

  const int tailLength = 8;

  for (int tail = 0; tail < tailLength; ++tail) {

    int index = head - direction * tail;

    if (wrap) {

      index = (
        index % NUM_LEDS + NUM_LEDS
      ) % NUM_LEDS;

    } else if (
      index < 0 || index >= NUM_LEDS
    ) {

      continue;
    }

    uint8_t fade =
      255 - tail * 255 / tailLength;

    uint8_t level =
      LEDScaleLevel(ledBrightness, fade);

    uint32_t colour = LEDHSV(
      hue - tail * 1800,
      255,
      level
    );

    // Preserve the brighter colour where
    // two comet trails overlap.
    uint32_t old = strip.getPixelColor(index);

    uint8_t r = max(
      (uint8_t)(old >> 16),
      (uint8_t)(colour >> 16)
    );

    uint8_t g = max(
      (uint8_t)(old >> 8),
      (uint8_t)(colour >> 8)
    );

    uint8_t b = max(
      (uint8_t)old,
      (uint8_t)colour
    );

    strip.setPixelColor(index, r, g, b);
  }
}

inline void LEDRenderComet(uint32_t t) {

  uint32_t step = t / 85UL;

  uint16_t hue =
    (uint16_t)(t * 13UL);

  if (ledVariant == 0) {

    LEDDrawComet(
      step % NUM_LEDS,
      1,
      hue,
      true
    );

  } else if (ledVariant == 1) {

    LEDDrawComet(
      step % NUM_LEDS,
      1,
      hue,
      true
    );

    LEDDrawComet(
      NUM_LEDS - 1 - (step % NUM_LEDS),
      -1,
      hue + 32768,
      true
    );

  } else {

    const int travel = NUM_LEDS - 1;

    int position =
      step % (travel * 2);

    int direction =
      position < travel ? 1 : -1;

    int head =
      position <= travel
        ? position
        : travel * 2 - position;

    LEDDrawComet(
      head,
      direction,
      hue,
      false
    );
  }
}

// ==========================================
// USER EFFECT RENDERER
// ==========================================

inline void LEDRenderEffect(uint32_t now) {

  uint32_t t = LEDAnimationTime(now);

  switch (ledEffect) {

    case LED_RAINBOW:
      LEDRenderRainbow(t);
      break;

    case LED_WAVE:
      LEDRenderWave(t);
      break;

    case LED_BREATHING:
      LEDRenderBreathing(t);
      break;

    case LED_CYCLE:
      LEDRenderCycle(t);
      break;

    case LED_COMET:
      LEDRenderComet(t);
      break;

    case LED_STATIC:
    default:
      strip.fill(
        LEDScaled(
          ledRed,
          ledGreen,
          ledBlue,
          ledBrightness
        )
      );
      break;
  }
}

// ==========================================
// MAIN LED UPDATE
// ==========================================

inline void LEDUpdate() {

  if (!ledReady) return;

  uint32_t now = millis();

  // Expire temporary alerts even if suspended.

  if (blinking && now - blinkStart >= 1800UL) {

    blinking = false;
    ledDirty = true;
  }

  if (timerAlert &&
      now - timerAlertStart >= 3000UL) {

    timerAlert = false;
    ledDirty = true;
  }

  if (ledSuspended) return;

  bool animated =
    blinking ||
    timerAlert ||
    (
      ledEnabled &&
      ledEffect != LED_STATIC &&
      !chargingEstimate &&
      !lowBattery
    );

  if (!ledDirty) {

    if (!animated) return;

    if (now - lastFrame < LED_FRAME_INTERVAL)
      return;
  }

  ledDirty = false;
  lastFrame = now;

  strip.clear();

  // PRIORITY 1: CHARGING

  if (chargingEstimate &&
      ledBatteryPercent >= 0) {

    int count =
      (ledBatteryPercent * NUM_LEDS + 50) / 100;

    uint8_t faint =
      (ledBrightness * 35 + 50) / 100;

    for (int i = 0; i < NUM_LEDS; ++i) {

      strip.setPixelColor(
        i,
        LEDScaled(
          0, 255, 0,
          i < count ? ledBrightness : faint
        )
      );
    }
  }

  // PRIORITY 2: LOW BATTERY

  else if (lowBattery) {

    strip.fill(
      LEDScaled(255, 0, 0, 5)
    );
  }

  // PRIORITY 3: TIMER ALERT

  else if (timerAlert) {

    if ((now - timerAlertStart) % 600 < 300) {

      strip.fill(
        LEDScaled(255, 220, 0, ledBrightness)
      );
    }
  }

  // PRIORITY 4: CONNECTION MODE ALERT

  else if (blinking) {

    if ((now - blinkStart) % 600 < 300) {

      static const uint8_t colors[4][3] = {
        {255, 255, 255},
        {0, 0, 255},
        {0, 255, 0},
        {180, 0, 255}
      };

      const uint8_t* c = colors[blinkMode];

      strip.fill(
        LEDScaled(
          c[0], c[1], c[2],
          ledBrightness
        )
      );
    }
  }

  // PRIORITY 5: USER RGB EFFECT

  else if (ledEnabled) {

    LEDRenderEffect(now);
  }

  strip.show();
}

inline void LEDApply() {

  ledDirty = true;
  LEDUpdate();
}

// ==========================================
// TEMPORARY LED ALERTS
// ==========================================

inline void LEDTimerAlert() {

  timerAlertStart = millis();
  timerAlert = true;

  LEDApply();
}

inline void LEDModeBlink(uint8_t mode) {

  if (mode > 3) return;

  blinkMode = mode;
  blinkStart = millis();
  blinking = true;

  LEDApply();
}

// ==========================================
// BATTERY AND CHARGING DETECTION
// ==========================================

inline void LEDBatteryUpdate(
  int percent,
  float voltage
) {

  ledBatteryPercent = percent;

  if (percent < 0) {

    lowBattery = false;
    chargingEstimate = false;

    trendReady = false;
    risingWindows = 0;
    flatWindows = 0;

    LEDApply();
    return;
  }

  if (percent < 20)
    lowBattery = true;

  else if (percent >= 22)
    lowBattery = false;

  uint32_t now = millis();

  if (!trendReady) {

    trendReady = true;
    trendVoltage = voltage;
    trendTime = now;

  } else if (now - trendTime >= 60000UL) {

    float delta = voltage - trendVoltage;

    trendVoltage = voltage;
    trendTime = now;

    if (delta >= 0.025f) {

      if (risingWindows < 2)
        ++risingWindows;

      flatWindows = 0;

      if (risingWindows >= 2)
        chargingEstimate = true;

    } else {

      risingWindows = 0;

      if (flatWindows < 3)
        ++flatWindows;

      if (delta <= -0.025f ||
          flatWindows >= 3) {

        chargingEstimate = false;
      }
    }
  }

  LEDApply();
}

// ==========================================
// LED POWER CONTROL
// ==========================================

inline void LEDSetPower(bool enabled) {

  ledEnabled = enabled;

  KiraSave("ledOn", ledEnabled);

  LEDApply();
}

inline void LEDOn() {
  LEDSetPower(true);
}

inline void LEDOff() {
  LEDSetPower(false);
}

inline void LEDToggle() {
  LEDSetPower(!ledEnabled);
}

inline bool LEDGetPower() {
  return ledEnabled;
}

// ==========================================
// LED BRIGHTNESS CONTROL
// ==========================================

inline void LEDSetBrightness(int brightness) {

  ledBrightness = constrain(
    brightness,
    LED_MIN_BRIGHTNESS,
    LED_MAX_BRIGHTNESS
  );

  KiraSave("ledBright", ledBrightness);

  LEDApply();
}

inline void LEDBrightnessUp() {

  LEDSetBrightness(
    ledBrightness + LED_BRIGHTNESS_STEP
  );
}

inline void LEDBrightnessDown() {

  LEDSetBrightness(
    ledBrightness - LED_BRIGHTNESS_STEP
  );
}

inline uint8_t LEDGetBrightness() {
  return ledBrightness;
}

// ==========================================
// EFFECT CONTROL
// ==========================================

inline void LEDSetEffect(int effect) {

  ledEffect = constrain(
    effect,
    0,
    (int)LED_EFFECT_COUNT - 1
  );

  ledVariant = 0;

  KiraSave("ledEffect", ledEffect);
  KiraSave("ledVariant", ledVariant);

  LEDResetAnimation();
  LEDApply();
}

inline void LEDNextEffect() {

  LEDSetEffect(
    (ledEffect + 1) % LED_EFFECT_COUNT
  );
}

inline void LEDPreviousEffect() {

  LEDSetEffect(
    (ledEffect + LED_EFFECT_COUNT - 1)
    % LED_EFFECT_COUNT
  );
}

inline uint8_t LEDGetEffect() {
  return ledEffect;
}

inline const char* LEDGetEffectName() {
  return ledEffectNames[ledEffect];
}

// ==========================================
// VARIANT CONTROL
// ==========================================

inline void LEDSetVariant(int variant) {

  ledVariant = ledEffect == LED_STATIC
    ? 0
    : constrain(variant, 0, 2);

  KiraSave("ledVariant", ledVariant);

  LEDResetAnimation();
  LEDApply();
}

inline void LEDNextVariant() {

  LEDSetVariant(
    (ledVariant + 1) % 3
  );
}

inline void LEDPreviousVariant() {

  LEDSetVariant(
    (ledVariant + 2) % 3
  );
}

inline uint8_t LEDGetVariant() {
  return ledVariant;
}

inline const char* LEDGetVariantName() {

  return ledVariantNames[ledEffect][ledVariant];
}

// ==========================================
// ANIMATION SPEED CONTROL
// ==========================================

inline void LEDSetSpeed(int speed) {

  ledSpeed = constrain(speed, 0, 2);

  KiraSave("ledSpeed", ledSpeed);

  LEDResetAnimation();
  LEDApply();
}

inline void LEDSpeedUp() {
  LEDSetSpeed(ledSpeed + 1);
}

inline void LEDSpeedDown() {
  LEDSetSpeed(ledSpeed - 1);
}

inline uint8_t LEDGetSpeed() {
  return ledSpeed;
}

inline const char* LEDGetSpeedName() {
  return ledSpeedNames[ledSpeed];
}

// ==========================================
// STATIC CUSTOM COLOUR CONTROL
// ==========================================

inline void LEDColor(
  uint8_t r,
  uint8_t g,
  uint8_t b
) {

  ledRed = r;
  ledGreen = g;
  ledBlue = b;

  ledEffect = LED_STATIC;
  ledVariant = 0;

  KiraSave(
    "ledRGB",
    ((uint32_t)r << 16) |
    ((uint32_t)g << 8) |
    b
  );

  KiraSave("ledEffect", ledEffect);
  KiraSave("ledVariant", ledVariant);

  LEDResetAnimation();
  LEDApply();
}

// Preview a colour without writing flash.

inline void LEDPreviewColor(
  uint8_t r,
  uint8_t g,
  uint8_t b
) {

  ledRed = r;
  ledGreen = g;
  ledBlue = b;

  ledEffect = LED_STATIC;
  ledVariant = 0;

  LEDApply();
}

// Save the previewed colour.

inline void LEDSaveColor() {

  LEDColor(ledRed, ledGreen, ledBlue);
}

// Full-spectrum colour selection.

inline void LEDSetHSV(
  uint16_t hue,
  uint8_t saturation = 255,
  uint8_t value = 255
) {

  uint32_t rgb =
    strip.ColorHSV(hue, saturation, value);

  LEDColor(
    (uint8_t)(rgb >> 16),
    (uint8_t)(rgb >> 8),
    (uint8_t)rgb
  );
}

inline uint8_t LEDGetRed() {
  return ledRed;
}

inline uint8_t LEDGetGreen() {
  return ledGreen;
}

inline uint8_t LEDGetBlue() {
  return ledBlue;
}

inline uint32_t LEDGetColor() {

  return
    ((uint32_t)ledRed << 16) |
    ((uint32_t)ledGreen << 8) |
    ledBlue;
}

// ==========================================
// PRESET COLOURS
// ==========================================

inline void LEDWarm() {
  LEDColor(WARM_R, WARM_G, WARM_B);
}

inline void LEDWhite() {
  LEDColor(255, 255, 255);
}

inline void LEDRed() {
  LEDColor(255, 0, 0);
}

inline void LEDGreen() {
  LEDColor(0, 255, 0);
}

inline void LEDBlue() {
  LEDColor(0, 0, 255);
}

inline void LEDOrange() {
  LEDColor(255, 100, 0);
}

inline void LEDYellow() {
  LEDColor(255, 255, 0);
}

inline void LEDCyan() {
  LEDColor(0, 255, 255);
}

inline void LEDPurple() {
  LEDColor(128, 0, 255);
}

inline void LEDPink() {
  LEDColor(255, 40, 140);
}

inline void LEDMagenta() {
  LEDColor(255, 0, 255);
}

inline void LEDMint() {
  LEDColor(0, 255, 150);
}

inline void LEDTeal() {
  LEDColor(0, 180, 150);
}

inline void LEDGold() {
  LEDColor(255, 190, 0);
}

inline void LEDLime() {
  LEDColor(140, 255, 0);
}

inline void LEDSkyBlue() {
  LEDColor(0, 160, 255);
}

inline void LEDLavender() {
  LEDColor(180, 120, 255);
}

inline void LEDCrimson() {
  LEDColor(220, 0, 60);
}

// ==========================================
// LED INITIALIZATION
// ==========================================

inline void LEDInit() {

  ledEnabled =
    KiraGet("ledOn", 1) != 0;

  ledBrightness = constrain(
    KiraGet("ledBright", LED_BRIGHTNESS),
    5UL,
    50UL
  );

  uint32_t rgb =
    KiraGet("ledRGB", 0xFFB464);

  ledRed   = (uint8_t)(rgb >> 16);
  ledGreen = (uint8_t)(rgb >> 8);
  ledBlue  = (uint8_t)rgb;

  ledEffect = constrain(
    (int)KiraGet("ledEffect", LED_STATIC),
    0,
    (int)LED_EFFECT_COUNT - 1
  );

  ledVariant = constrain(
    (int)KiraGet("ledVariant", 0),
    0,
    2
  );

  ledSpeed = constrain(
    (int)KiraGet("ledSpeed", LED_MEDIUM),
    0,
    2
  );

  if (ledEffect == LED_STATIC)
    ledVariant = 0;

  strip.begin();

  // Brightness is handled in software.
  strip.setBrightness(255);

  ledReady = true;

  LEDResetAnimation();

  LEDApply();
}
