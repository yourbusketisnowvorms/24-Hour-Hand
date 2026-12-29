#include "app_state.h"
#include "settings.h"

ClaySettings g_settings;
SunsetCache g_sunset_cache = {
  .sunset_min = DEFAULT_SUNSET_MIN,
  .year = -1,
  .yday = -1,
  .offset_min = 9999,
  .lat_e4 = 0,
  .lon_e4 = 0,
};
bool g_badge_cache_valid = false;
BadgeCache g_badge_cache;

void load_sunset_cache(void) {
  SunsetCache loaded;
  if (persist_read_data(SUNSET_CACHE_KEY, &loaded, sizeof(loaded)) == (int)sizeof(loaded)) {
    g_sunset_cache = loaded;
  }
}

void save_sunset_cache(void) {
  persist_write_data(SUNSET_CACHE_KEY, &g_sunset_cache, sizeof(g_sunset_cache));
}

void load_badge_cache(void) {
  BadgeCache loaded;
  if (persist_read_data(BADGE_CACHE_KEY, &loaded, sizeof(loaded)) == (int)sizeof(loaded)) {
    g_badge_cache = loaded;
    g_badge_cache_valid = true;
  }
}

void save_badge_cache(void) {
  persist_write_data(BADGE_CACHE_KEY, &g_badge_cache, sizeof(g_badge_cache));
}

static int32_t tuple_to_int(const Tuple *t) {
  if (!t || t->length == 0) {
    return 0;
  }
  if (t->type == TUPLE_CSTRING) {
    return atoi(t->value->cstring);
  }
  if (t->type == TUPLE_UINT) {
    if (t->length == 1) {
      return (int32_t)t->value->uint8;
    } else if (t->length == 2) {
      return (int32_t)t->value->uint16;
    } else if (t->length == 4) {
      return (int32_t)t->value->uint32;
    }
    return 0;
  }
  if (t->type == TUPLE_INT) {
    if (t->length == 1) {
      return (int32_t)t->value->int8;
    } else if (t->length == 2) {
      return (int32_t)t->value->int16;
    } else if (t->length == 4) {
      return t->value->int32;
    }
    return 0;
  }
  return 0;
}

void default_settings(void) {
  g_settings.background_color = GColorWhite;
  g_settings.tick_color = GColorBlack;
  g_settings.hand_color = GColorOrange;
  g_settings.center_ring_color = GColorBlack;
  g_settings.hand_shape = HAND_SHAPE_LINE;
  g_settings.hand_width = 3;
  g_settings.hand_length_pct = 75;
  g_settings.hand_tail_pct = 15;
  g_settings.update_interval = 1;
  g_settings.dial_mode = DIAL_MODE_NOON_TOP;
  g_settings.ora_italica_avemaria = 0;
  g_settings.has_location = 0;
  g_settings.lat_e4 = 0;
  g_settings.lon_e4 = 0;
  g_settings.dial_style = DIAL_STYLE_ROMAN;
  g_settings.roman_radial = 1;
  g_settings.cardinal_style = CARDINAL_STYLE_ARABIC;
  g_settings.numeral_font = NUMERAL_FONT_SERIF;
  g_settings.numeral_size = NUMERAL_SIZE_LARGE;
  g_settings.numeral_bold = 1;
  g_settings.date_layout = DATE_LAYOUT_RING;
  g_settings.date_format = DATE_FORMAT_MON_DAY;
  g_settings.date_weekday = 0;
  g_settings.date_position = DATE_POS_BOTTOM;
  g_settings.date_style = DATE_STYLE_BOXED;
  g_settings.date_auto_flip = 0;
  g_settings.date_font = NUMERAL_FONT_SERIF;
  g_settings.date_size = NUMERAL_SIZE_SMALL;
  g_settings.date_bold = 0;
  g_settings.date_color = GColorBlack;
  g_settings.date_accent_color = GColorOrange;
}

void load_settings(void) {
  default_settings();
  ClaySettings loaded;
  if (persist_read_data(SETTINGS_KEY, &loaded, sizeof(loaded)) == (int)sizeof(loaded)) {
    g_settings = loaded;
  } else if (persist_exists(SETTINGS_KEY_V9)) {
    persist_read_data(SETTINGS_KEY_V9, &g_settings, offsetof(ClaySettings, date_layout));
  } else if (persist_exists(SETTINGS_KEY_V8)) {
    persist_read_data(SETTINGS_KEY_V8, &g_settings, offsetof(ClaySettings, numeral_size));
    // V8 had 5 presets (0 Classic, 1 Thin, 2 Serif, 3 Modern, 4 Compact); clamp to new 0..2 range.
    if (g_settings.numeral_font == 2) {
      g_settings.numeral_font = NUMERAL_FONT_SERIF;
    } else if (g_settings.numeral_font == 3) {
      g_settings.numeral_font = NUMERAL_FONT_MONO;
    } else {
      g_settings.numeral_font = NUMERAL_FONT_SANS;
    }
  } else if (persist_exists(SETTINGS_KEY_V7)) {
    persist_read_data(SETTINGS_KEY_V7, &g_settings, offsetof(ClaySettings, numeral_font));
  } else if (persist_exists(SETTINGS_KEY_V6)) {
    persist_read_data(SETTINGS_KEY_V6, &g_settings, offsetof(ClaySettings, cardinal_style));
  } else if (persist_exists(SETTINGS_KEY_V5)) {
    persist_read_data(SETTINGS_KEY_V5, &g_settings, offsetof(ClaySettings, roman_radial));
  } else if (persist_exists(SETTINGS_KEY_V4)) {
    persist_read_data(SETTINGS_KEY_V4, &g_settings, offsetof(ClaySettings, dial_style));
  } else if (persist_exists(SETTINGS_KEY_V3)) {
    persist_read_data(SETTINGS_KEY_V3, &g_settings, offsetof(ClaySettings, dial_mode));
  } else if (persist_exists(SETTINGS_KEY_V2)) {
    persist_read_data(SETTINGS_KEY_V2, &g_settings, offsetof(ClaySettings, update_interval));
  }
  g_settings.update_interval = (uint8_t)clamp_int(g_settings.update_interval, 1, 60);
}

void save_settings(void) {
  persist_write_data(SETTINGS_KEY, &g_settings, sizeof(g_settings));
}

void inbox_received_handler(DictionaryIterator *iter, void *context) {
  typedef struct {
    uint32_t key;
    uint16_t offset;
  } ColorSettingSpec;

  typedef struct {
    uint32_t key;
    uint16_t offset;
    uint8_t min_val;
    uint8_t max_val;
    uint8_t is_bool;
  } Uint8SettingSpec;

  const ColorSettingSpec k_colors[] = {
    { MESSAGE_KEY_BackgroundColor, offsetof(ClaySettings, background_color) },
    { MESSAGE_KEY_TickColor,       offsetof(ClaySettings, tick_color) },
    { MESSAGE_KEY_HandColor,       offsetof(ClaySettings, hand_color) },
    { MESSAGE_KEY_CenterRingColor, offsetof(ClaySettings, center_ring_color) },
    { MESSAGE_KEY_DateColor,       offsetof(ClaySettings, date_color) },
    { MESSAGE_KEY_DateAccentColor, offsetof(ClaySettings, date_accent_color) },
  };

  const Uint8SettingSpec k_u8[] = {
    { MESSAGE_KEY_HandShape,          offsetof(ClaySettings, hand_shape),           HAND_SHAPE_LINE,      HAND_SHAPE_ARROW,            0 },
    { MESSAGE_KEY_HandWidth,          offsetof(ClaySettings, hand_width),           1,                    12,                          0 },
    { MESSAGE_KEY_HandLength,         offsetof(ClaySettings, hand_length_pct),      40,                   90,                          0 },
    { MESSAGE_KEY_HandTailLength,     offsetof(ClaySettings, hand_tail_pct),        0,                    35,                          0 },
    { MESSAGE_KEY_DialStyle,          offsetof(ClaySettings, dial_style),           DIAL_STYLE_TICKS,     DIAL_STYLE_CARDINAL_NUMBERS, 0 },
    { MESSAGE_KEY_CardinalStyle,      offsetof(ClaySettings, cardinal_style),       CARDINAL_STYLE_ARABIC,CARDINAL_STYLE_ROMAN,        0 },
    { MESSAGE_KEY_RomanRadial,        offsetof(ClaySettings, roman_radial),         0,                    1,                           1 },
    { MESSAGE_KEY_NumeralFont,        offsetof(ClaySettings, numeral_font),         NUMERAL_FONT_SANS,    NUMERAL_FONT_MONO,           0 },
    { MESSAGE_KEY_NumeralSize,        offsetof(ClaySettings, numeral_size),         NUMERAL_SIZE_SMALL,   NUMERAL_SIZE_LARGE,          0 },
    { MESSAGE_KEY_NumeralBold,        offsetof(ClaySettings, numeral_bold),         0,                    1,                           1 },
    { MESSAGE_KEY_OraItalicaAvemaria, offsetof(ClaySettings, ora_italica_avemaria), 0,                    1,                           1 },
    { MESSAGE_KEY_DateLayout,         offsetof(ClaySettings, date_layout),          DATE_LAYOUT_OFF,      DATE_LAYOUT_BOTH,            0 },
    { MESSAGE_KEY_DateFormat,         offsetof(ClaySettings, date_format),          DATE_FORMAT_DAY,      DATE_FORMAT_ROMAN_BOTH,      0 },
    { MESSAGE_KEY_DateWeekday,        offsetof(ClaySettings, date_weekday),         0,                    1,                           1 },
    { MESSAGE_KEY_DatePosition,       offsetof(ClaySettings, date_position),        DATE_POS_BOTTOM,      DATE_POS_LEFT,               0 },
    { MESSAGE_KEY_DateStyle,          offsetof(ClaySettings, date_style),           DATE_STYLE_PLAIN,     DATE_STYLE_INVERTED,         0 },
    { MESSAGE_KEY_DateAutoFlip,       offsetof(ClaySettings, date_auto_flip),       0,                    1,                           1 },
    { MESSAGE_KEY_DateFont,           offsetof(ClaySettings, date_font),            NUMERAL_FONT_SANS,    NUMERAL_FONT_MONO,           0 },
    { MESSAGE_KEY_DateSize,           offsetof(ClaySettings, date_size),            NUMERAL_SIZE_SMALL,   NUMERAL_SIZE_LARGE,          0 },
    { MESSAGE_KEY_DateBold,           offsetof(ClaySettings, date_bold),            0,                    1,                           1 },
  };

  bool updated = false;
  bool interval_updated = false;
  uint8_t prev_date_layout = g_settings.date_layout;
  uint8_t *base = (uint8_t *)&g_settings;

  for (size_t i = 0; i < ARRAY_LENGTH(k_colors); i++) {
    Tuple *t = dict_find(iter, k_colors[i].key);
    if (t) {
      GColor val = GColorFromHEX((uint32_t)tuple_to_int(t));
      GColor *dst = (GColor *)(base + k_colors[i].offset);
      if (!gcolor_equal(val, *dst)) {
        *dst = val;
        updated = true;
      }
    }
  }

  for (size_t i = 0; i < ARRAY_LENGTH(k_u8); i++) {
    Tuple *t = dict_find(iter, k_u8[i].key);
    if (t) {
      int32_t raw = tuple_to_int(t);
      uint8_t val = k_u8[i].is_bool
        ? (raw ? 1 : 0)
        : (uint8_t)clamp_int(raw, k_u8[i].min_val, k_u8[i].max_val);
      uint8_t *dst = base + k_u8[i].offset;
      if (val != *dst) {
        *dst = val;
        updated = true;
      }
    }
  }

  Tuple *interval_t = dict_find(iter, MESSAGE_KEY_UpdateInterval);
  if (interval_t) {
    uint8_t interval = (uint8_t)clamp_int(tuple_to_int(interval_t), 1, 60);
    if (interval != g_settings.update_interval) {
      g_settings.update_interval = interval;
      interval_updated = true;
      updated = true;
    }
  }

  Tuple *dial_mode_t = dict_find(iter, MESSAGE_KEY_DialMode);
  if (dial_mode_t) {
    uint8_t mode = (uint8_t)clamp_int(tuple_to_int(dial_mode_t),
                                      DIAL_MODE_NOON_TOP, DIAL_MODE_ORA_ITALICA);
    if (mode != g_settings.dial_mode) {
      g_settings.dial_mode = mode;
      g_sunset_cache.yday = -1;
      updated = true;
    }
  }

  Tuple *lat_t = dict_find(iter, MESSAGE_KEY_LocationLat);
  Tuple *lon_t = dict_find(iter, MESSAGE_KEY_LocationLon);
  if (lat_t && lon_t) {
    int32_t new_lat = clamp_int(tuple_to_int(lat_t), -900000, 900000);
    int32_t new_lon = clamp_int(tuple_to_int(lon_t), -1800000, 1800000);
    if (!g_settings.has_location || new_lat != g_settings.lat_e4 || new_lon != g_settings.lon_e4) {
      g_settings.lat_e4 = new_lat;
      g_settings.lon_e4 = new_lon;
      g_settings.has_location = 1;
      g_sunset_cache.yday = -1;
      updated = true;
    }
  }

  if (updated) {
    save_settings();
    bool date_toggle_changed =
      ((g_settings.date_layout != DATE_LAYOUT_OFF) != (prev_date_layout != DATE_LAYOUT_OFF));
    app_on_settings_saved(interval_updated, date_toggle_changed);
  }
}
