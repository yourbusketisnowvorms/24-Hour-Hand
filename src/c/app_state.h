#pragma once

#include <pebble.h>

// #define DEBUG_FAST_FORWARD 1

#define DEFAULT_SUNSET_MIN (18 * 60)

// Bumped when ClaySettings layout/defaults changed.
#define SETTINGS_KEY 10
#define BADGE_CACHE_KEY 11
#define SUNSET_CACHE_KEY 12
#define SETTINGS_KEY_V9 9
#define SETTINGS_KEY_V8 8
#define SETTINGS_KEY_V7 7
#define SETTINGS_KEY_V6 6
#define SETTINGS_KEY_V5 5
#define SETTINGS_KEY_V4 4
#define SETTINGS_KEY_V3 3
#define SETTINGS_KEY_V2 2

// Reference dial radius (gabbro 260x260) used to scale proportional sizes.
#define REF_DIAL_RADIUS 130

typedef enum {
  DIAL_MODE_NOON_TOP = 0,
  DIAL_MODE_MIDNIGHT_TOP = 1,
  DIAL_MODE_ORA_ITALICA = 2,
} DialMode;

typedef enum {
  DIAL_STYLE_TICKS = 0,
  DIAL_STYLE_ROMAN = 1,
  DIAL_STYLE_NUMBERS = 2,
  DIAL_STYLE_CARDINAL_NUMBERS = 3,
} DialStyle;

typedef enum {
  CARDINAL_STYLE_ARABIC = 0,
  CARDINAL_STYLE_ROMAN = 1,
} CardinalStyle;

typedef enum {
  NUMERAL_FONT_SANS = 0,
  NUMERAL_FONT_SERIF = 1,
  NUMERAL_FONT_MONO = 2,
} NumeralFont;

typedef enum {
  NUMERAL_SIZE_SMALL = 0,
  NUMERAL_SIZE_MEDIUM = 1,
  NUMERAL_SIZE_LARGE = 2,
} NumeralSize;

typedef enum {
  HAND_SHAPE_LINE = 0,
  HAND_SHAPE_TAPERED = 1,
  HAND_SHAPE_SWORD = 2,
  HAND_SHAPE_ARROW = 3,
} HandShape;

typedef enum {
  DATE_LAYOUT_OFF = 0,
  DATE_LAYOUT_WINDOW = 1,
  DATE_LAYOUT_RING = 2,
  DATE_LAYOUT_BOTH = 3,
} DateLayout;

typedef enum {
  DATE_FORMAT_DAY = 0,
  DATE_FORMAT_MON_DAY = 1,
  DATE_FORMAT_DAY_MON = 2,
  DATE_FORMAT_NUM_MD = 3,
  DATE_FORMAT_NUM_DM = 4,
  DATE_FORMAT_ROMAN_MON = 5,
  DATE_FORMAT_ROMAN_BOTH = 6,
} DateFormat;

typedef enum {
  DATE_POS_BOTTOM = 0,
  DATE_POS_TOP = 1,
  DATE_POS_RIGHT = 2,
  DATE_POS_LEFT = 3,
} DatePosition;

typedef enum {
  DATE_STYLE_PLAIN = 0,
  DATE_STYLE_BOXED = 1,
  DATE_STYLE_INVERTED = 2,
} DateStyle;

typedef struct ClaySettings {
  GColor background_color;
  GColor tick_color;
  GColor hand_color;
  GColor center_ring_color;
  uint8_t hand_shape;
  uint8_t hand_width;
  uint8_t hand_length_pct;
  uint8_t hand_tail_pct;
  uint8_t update_interval;
  uint8_t dial_mode;
  uint8_t ora_italica_avemaria;
  uint8_t has_location;
  int32_t lat_e4;
  int32_t lon_e4;
  uint8_t dial_style;
  uint8_t roman_radial;
  uint8_t cardinal_style;
  uint8_t numeral_font;
  uint8_t numeral_size;
  uint8_t numeral_bold;
  uint8_t date_layout;
  uint8_t date_format;
  uint8_t date_weekday;
  uint8_t date_position;
  uint8_t date_style;
  uint8_t date_auto_flip;
  uint8_t date_font;
  uint8_t date_size;
  uint8_t date_bold;
  GColor date_color;
  GColor date_accent_color;
} ClaySettings;

typedef struct {
  int16_t sunset_min;
  int16_t year;
  int16_t yday;
  int16_t offset_min;
  int32_t lat_e4;
  int32_t lon_e4;
} SunsetCache;

typedef struct {
  int16_t shift_x;
  int16_t shift_y;
  int16_t radius;
  uint8_t mon;
  uint8_t font;
  uint8_t size;
  uint8_t bold;
} BadgeCache;

extern ClaySettings g_settings;
extern struct tm g_current_time;
extern SunsetCache g_sunset_cache;
extern bool g_badge_cache_valid;
extern BadgeCache g_badge_cache;

static inline int32_t min_int(int32_t a, int32_t b) {
  return (a < b) ? a : b;
}

static inline int32_t max_int(int32_t a, int32_t b) {
  return (a > b) ? a : b;
}

static inline int32_t clamp_int(int32_t val, int32_t lo, int32_t hi) {
  return min_int(max_int(val, lo), hi);
}

static inline int32_t div_round(int32_t num, int32_t den) {
  return (num >= 0) ? (num + den / 2) / den : (num - den / 2) / den;
}

static inline int32_t scale_px(int32_t ref_px, int32_t radius, int32_t min_px) {
  int32_t scaled = div_round(ref_px * radius, REF_DIAL_RADIUS);
  return max_int(scaled, min_px);
}

static inline int hour_label_at_slot(int slot) {
  if (g_settings.dial_mode == DIAL_MODE_MIDNIGHT_TOP) {
    return slot % 24;
  }
  if (g_settings.dial_mode == DIAL_MODE_ORA_ITALICA) {
    return (slot + 18) % 24;
  }
  return (slot + 12) % 24;
}

static inline GBitmap *capture_supported_fb(GContext *ctx, bool *out_is_8bit) {
  GBitmap *fb = graphics_capture_frame_buffer(ctx);
  if (!fb) {
    return NULL;
  }
  GBitmapFormat fmt = gbitmap_get_format(fb);
  bool is_8bit = (fmt == GBitmapFormat8Bit || fmt == GBitmapFormat8BitCircular);
  if (!is_8bit && fmt != GBitmapFormat1Bit) {
    graphics_release_frame_buffer(ctx, fb);
    return NULL;
  }
  if (out_is_8bit) {
    *out_is_8bit = is_8bit;
  }
  return fb;
}

void blend_fb_pixel(GBitmapDataRowInfo row_info, int32_t x, GColor8 src,
                    int32_t cov, bool is_8bit, bool bw_white);
void app_on_settings_saved(bool interval_updated, bool date_toggle_changed);
