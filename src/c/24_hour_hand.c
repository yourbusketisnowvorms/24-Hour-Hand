#include "app_state.h"
#include "roman.h"
#include "settings.h"
#include "solar.h"

struct tm g_current_time;

static Window *s_main_window;
static Layer *s_canvas_layer;

static GFont s_custom_font = NULL;
static uint32_t s_loaded_font_res_id = 0;
static GFont s_date_font = NULL;
static uint32_t s_loaded_date_font_res_id = 0;
static GFont s_ring_font = NULL;
static uint32_t s_loaded_ring_font_res_id = 0;

static const int16_t k_date_px[3] = { 12, 14, 18 };

static void unload_font_slot(GFont *slot, uint32_t *loaded_id) {
  if (*slot) {
    fonts_unload_custom_font(*slot);
    *slot = NULL;
    *loaded_id = 0;
  }
}

static GFont load_cached_font(GFont *slot, uint32_t *loaded_id, uint32_t res_id) {
  if (*slot && *loaded_id == res_id) {
    return *slot;
  }
  unload_font_slot(slot, loaded_id);
  *slot = fonts_load_custom_font(resource_get_handle(res_id));
  if (*slot) {
    *loaded_id = res_id;
  }
  return *slot;
}

static uint32_t date_font_res_id(int font_idx, int bold_idx, int size_idx) {
  static const uint32_t k_date_font_res[3][2][3] = {
    { // SANS
      { RESOURCE_ID_FONT_DATE_SANS_REG_12, RESOURCE_ID_FONT_DATE_SANS_REG_14, RESOURCE_ID_FONT_DATE_SANS_REG_18 },
      { RESOURCE_ID_FONT_DATE_SANS_BOLD_12, RESOURCE_ID_FONT_DATE_SANS_BOLD_14, RESOURCE_ID_FONT_DATE_SANS_BOLD_18 },
    },
    { // SERIF
      { RESOURCE_ID_FONT_DATE_SERIF_REG_12, RESOURCE_ID_FONT_DATE_SERIF_REG_14, RESOURCE_ID_FONT_DATE_SERIF_REG_18 },
      { RESOURCE_ID_FONT_DATE_SERIF_BOLD_12, RESOURCE_ID_FONT_DATE_SERIF_BOLD_14, RESOURCE_ID_FONT_DATE_SERIF_BOLD_18 },
    },
    { // MONO
      { RESOURCE_ID_FONT_DATE_MONO_REG_12, RESOURCE_ID_FONT_DATE_MONO_REG_14, RESOURCE_ID_FONT_DATE_MONO_REG_18 },
      { RESOURCE_ID_FONT_DATE_MONO_BOLD_12, RESOURCE_ID_FONT_DATE_MONO_BOLD_14, RESOURCE_ID_FONT_DATE_MONO_BOLD_18 },
    },
  };
  int f = (font_idx >= 0 && font_idx <= 2) ? font_idx : 0;
  int b = bold_idx ? 1 : 0;
  int s = (size_idx >= 0 && size_idx <= 2) ? size_idx : 1;
  return k_date_font_res[f][b][s];
}

static GFont get_shared_date_font(GFont *slot, uint32_t *loaded_id,
                                  GFont other_slot, uint32_t other_id, int size_idx) {
  uint32_t res_id = date_font_res_id(g_settings.date_font, g_settings.date_bold, size_idx);
  if (s_custom_font && s_loaded_font_res_id == res_id) {
    return s_custom_font;
  }
  if (other_slot && other_id == res_id) {
    return other_slot;
  }
  return load_cached_font(slot, loaded_id, res_id);
}

static GFont get_numeral_font(int size_idx) {
  // Reuse the 12/14/18px FONT_DATE_* resources (strict superset of [0-9]);
  // only 24/30px cardinal Arabic numerals have dedicated [0-9] resources.
  static const uint32_t k_large_font_res[3][2][2] = {
    { // SANS
      { RESOURCE_ID_FONT_SANS_REG_24, RESOURCE_ID_FONT_SANS_REG_30 },
      { RESOURCE_ID_FONT_SANS_BOLD_24, RESOURCE_ID_FONT_SANS_BOLD_30 },
    },
    { // SERIF
      { RESOURCE_ID_FONT_SERIF_REG_24, RESOURCE_ID_FONT_SERIF_REG_30 },
      { RESOURCE_ID_FONT_SERIF_BOLD_24, RESOURCE_ID_FONT_SERIF_BOLD_30 },
    },
    { // MONO
      { RESOURCE_ID_FONT_MONO_REG_24, RESOURCE_ID_FONT_MONO_REG_30 },
      { RESOURCE_ID_FONT_MONO_BOLD_24, RESOURCE_ID_FONT_MONO_BOLD_30 },
    },
  };
  int f = (g_settings.numeral_font <= 2) ? g_settings.numeral_font : 0;
  int b = g_settings.numeral_bold ? 1 : 0;
  int s = (size_idx >= 0 && size_idx <= 4) ? size_idx : 1;
  uint32_t res_id = (s <= 2) ? date_font_res_id(f, b, s) : k_large_font_res[f][b][s - 3];
  if (s_date_font && s_loaded_date_font_res_id == res_id) {
    return s_date_font;
  }
  if (s_ring_font && s_loaded_ring_font_res_id == res_id) {
    return s_ring_font;
  }
  return load_cached_font(&s_custom_font, &s_loaded_font_res_id, res_id);
}

#ifdef DEBUG_FAST_FORWARD
static AppTimer *s_debug_timer;
static int s_debug_minutes = 0;

static void debug_timer_cb(void *context);

static void schedule_debug_timer(void) {
  if (s_debug_timer) {
    app_timer_cancel(s_debug_timer);
    s_debug_timer = NULL;
  }
  uint8_t interval = g_settings.update_interval ? g_settings.update_interval : 1;
  int step = interval - (s_debug_minutes % interval);
  s_debug_timer = app_timer_register((uint32_t)step * 25, debug_timer_cb, (void *)(intptr_t)step);
}

static void debug_timer_cb(void *context) {
  s_debug_timer = NULL;
  int step = (int)(intptr_t)context;
  s_debug_minutes = (s_debug_minutes + step) % 1440;
  g_current_time.tm_hour = s_debug_minutes / 60;
  g_current_time.tm_min = s_debug_minutes % 60;
  if (s_canvas_layer) {
    layer_mark_dirty(s_canvas_layer);
  }
  schedule_debug_timer();
}

void app_on_settings_saved(bool interval_updated, bool date_toggle_changed) {
  if (s_canvas_layer) {
    layer_mark_dirty(s_canvas_layer);
  }
  if (interval_updated) {
    schedule_debug_timer();
  }
}

#else // DEBUG_FAST_FORWARD

static AppTimer *s_update_timer = NULL;

static void cancel_update_timer(void) {
  if (s_update_timer) {
    app_timer_cancel(s_update_timer);
    s_update_timer = NULL;
  }
}

static void update_time(void) {
  time_t temp = time(NULL);
  struct tm *tick_time = localtime(&temp);
  if (!tick_time) {
    return;
  }
  g_current_time = *tick_time;
  if (s_canvas_layer) {
    layer_mark_dirty(s_canvas_layer);
  }
}

static void update_timer_cb(void *context);

static void schedule_next_update_timer(const struct tm *tm_now) {
  cancel_update_timer();
  uint8_t interval = g_settings.update_interval ? g_settings.update_interval : 1;
  if (interval <= 1 || interval >= 60) {
    return;
  }
  const struct tm *tm = tm_now;
  if (!tm) {
    time_t temp = time(NULL);
    tm = localtime(&temp);
    if (!tm) {
      return;
    }
  }
  int now_min = tm->tm_hour * 60 + tm->tm_min;
  int rem_min = interval - (now_min % interval);
  int wait_sec = rem_min * 60 - tm->tm_sec;
  if (wait_sec <= 0) {
    wait_sec += interval * 60;
  }
  if (g_settings.date_layout != DATE_LAYOUT_OFF) {
    int midnight_sec = (1440 - now_min) * 60 - tm->tm_sec;
    if (midnight_sec > 0 && midnight_sec < wait_sec) {
      wait_sec = midnight_sec;
    }
  }
  s_update_timer = app_timer_register((uint32_t)wait_sec * 1000, update_timer_cb, NULL);
}

static void update_timer_cb(void *context) {
  s_update_timer = NULL;
  update_time();
  schedule_next_update_timer(&g_current_time);
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  g_current_time = *tick_time;
  if (s_canvas_layer) {
    layer_mark_dirty(s_canvas_layer);
  }
}

static void configure_tick_timer(void) {
  cancel_update_timer();
  tick_timer_service_unsubscribe();
  if (g_settings.update_interval >= 60) {
    tick_timer_service_subscribe(HOUR_UNIT, tick_handler);
  } else if (g_settings.update_interval <= 1) {
    tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  } else {
    schedule_next_update_timer(&g_current_time);
  }
}

void app_on_settings_saved(bool interval_updated, bool date_toggle_changed) {
  if (s_canvas_layer) {
    layer_mark_dirty(s_canvas_layer);
  }
  if (interval_updated) {
    update_time();
    configure_tick_timer();
  } else if (date_toggle_changed &&
             g_settings.update_interval > 1 &&
             g_settings.update_interval < 60) {
    schedule_next_update_timer(NULL);
  }
}

#endif // DEBUG_FAST_FORWARD

static void draw_ticks(GContext *ctx, GRect dial_bounds, int32_t radius, bool skip_cardinal) {
  int32_t cx = dial_bounds.origin.x + radius;
  int32_t cy = dial_bounds.origin.y + radius;
  int32_t outer_r = radius - scale_px(8, radius, 2);
  int32_t cardinal_r = radius - scale_px(28, radius, 10);
  int32_t hour_r = radius - scale_px(22, radius, 8);
  int32_t half_r = radius - scale_px(15, radius, 5);
  uint8_t cardinal_stroke = (radius >= 100) ? 3 : 2;

  graphics_context_set_stroke_color(ctx, g_settings.tick_color);
  for (int i = 0; i < 48; i++) {
    if (skip_cardinal && (i % 12 == 0)) {
      continue;
    }
    int32_t angle = (TRIG_MAX_ANGLE * i) / 48;
    int32_t sin_a = sin_lookup(angle);
    int32_t cos_a = cos_lookup(angle);
    int32_t inner_r;

    if (i % 12 == 0) {
      graphics_context_set_stroke_width(ctx, cardinal_stroke);
      inner_r = cardinal_r;
    } else if (i % 2 == 0) {
      graphics_context_set_stroke_width(ctx, 2);
      inner_r = hour_r;
    } else {
      graphics_context_set_stroke_width(ctx, 1);
      inner_r = half_r;
    }

    GPoint p_outer = GPoint(cx + div_round(sin_a * outer_r, TRIG_MAX_RATIO),
                            cy - div_round(cos_a * outer_r, TRIG_MAX_RATIO));
    GPoint p_inner = GPoint(cx + div_round(sin_a * inner_r, TRIG_MAX_RATIO),
                            cy - div_round(cos_a * inner_r, TRIG_MAX_RATIO));
    graphics_draw_line(ctx, p_inner, p_outer);
  }
}

static void draw_arabic_with_font(GContext *ctx, GPoint center, int32_t radius,
                                  int size_idx, int32_t num_r, int slot_step) {
  static const int16_t k_px[5] = { 12, 14, 18, 24, 30 };
  int clamped_idx = clamp_int(size_idx, 0, 4);
  int32_t px_size = k_px[clamped_idx];
  GFont font = get_numeral_font(clamped_idx);
  if (!font) {
    return;
  }

  int32_t box_w = px_size * 2 + 12;
  int32_t box_h = px_size * 2;
  int32_t y_bias = (px_size >= 24) ? 4 : ((px_size >= 18) ? 3 : 2);

  graphics_context_set_text_color(ctx, g_settings.tick_color);
  for (int slot = 0; slot < 24; slot += slot_step) {
    int hour = hour_label_at_slot(slot);
    char buf[4];
    snprintf(buf, sizeof(buf), "%d", hour);

    int32_t angle = (TRIG_MAX_ANGLE * slot) / 24;
    int32_t px = center.x + div_round(sin_lookup(angle) * num_r, TRIG_MAX_RATIO);
    int32_t py = center.y - div_round(cos_lookup(angle) * num_r, TRIG_MAX_RATIO);
    GRect box = GRect(px - box_w / 2, py - (px_size / 2) - y_bias, box_w, box_h);
    graphics_draw_text(ctx, buf, font, box, GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentCenter, NULL);
  }
}

static void draw_arabic_numbers(GContext *ctx, GPoint center, int32_t radius) {
  int size_idx = clamp_int(g_settings.numeral_size, NUMERAL_SIZE_SMALL, NUMERAL_SIZE_LARGE);
  if (radius < 100 && size_idx > 0) {
    size_idx--;
  }
  draw_arabic_with_font(ctx, center, radius, size_idx, scale_px(110, radius, 48), 1);
}

static void draw_cardinal_numbers(GContext *ctx, GRect dial_bounds, GPoint center, int32_t radius) {
  draw_ticks(ctx, dial_bounds, radius, true);
  int size_idx = 2 + clamp_int(g_settings.numeral_size, NUMERAL_SIZE_SMALL, NUMERAL_SIZE_LARGE);
  if (radius < 100 && size_idx > 2) {
    size_idx--;
  }
  int32_t card_r = (size_idx >= 4) ? scale_px(111, radius, 48) : scale_px(115, radius, 50);
  draw_arabic_with_font(ctx, center, radius, size_idx, card_r, 6);
}

static int days_in_month(int year, int mon) {
  static const int8_t k_days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  if (mon < 0 || mon > 11) {
    return 30;
  }
  if (mon == 1 && is_leap_year(year)) {
    return 29;
  }
  return k_days[mon];
}

static void roman_day_str(int day, char *out, size_t len) {
  static const char *const k_tens[4] = { "", "X", "XX", "XXX" };
  static const char *const k_ones[10] = { "", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX" };
  int d = clamp_int(day, 1, 31);
  snprintf(out, len, "%s%s", k_tens[d / 10], k_ones[d % 10]);
}

static void format_date_lines(bool stack_weekday, char *line1, size_t l1_len,
                              char *line2, size_t l2_len) {
  static const char *const k_mon[12] = {
    "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
    "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"
  };
  static const char *const k_wday[7] = { "SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT" };
  static const char *const k_roman_mon[12] = {
    "I", "II", "III", "IV", "V", "VI",
    "VII", "VIII", "IX", "X", "XI", "XII"
  };

  int mon = clamp_int(g_current_time.tm_mon, 0, 11);
  int day = clamp_int(g_current_time.tm_mday, 1, 31);
  int wday = clamp_int(g_current_time.tm_wday, 0, 6);
  char date_buf[20];

  switch ((DateFormat)g_settings.date_format) {
    case DATE_FORMAT_DAY:
      snprintf(date_buf, sizeof(date_buf), "%d", day);
      break;
    case DATE_FORMAT_DAY_MON:
      snprintf(date_buf, sizeof(date_buf), "%d %s", day, k_mon[mon]);
      break;
    case DATE_FORMAT_NUM_MD:
      snprintf(date_buf, sizeof(date_buf), "%d/%d", mon + 1, day);
      break;
    case DATE_FORMAT_NUM_DM:
      snprintf(date_buf, sizeof(date_buf), "%d/%d", day, mon + 1);
      break;
    case DATE_FORMAT_ROMAN_MON:
      snprintf(date_buf, sizeof(date_buf), "%s %d", k_roman_mon[mon], day);
      break;
    case DATE_FORMAT_ROMAN_BOTH: {
      char rday[10];
      roman_day_str(day, rday, sizeof(rday));
      snprintf(date_buf, sizeof(date_buf), "%s·%s", k_roman_mon[mon], rday);
      break;
    }
    case DATE_FORMAT_MON_DAY:
    default:
      snprintf(date_buf, sizeof(date_buf), "%s %d", k_mon[mon], day);
      break;
  }

  line2[0] = '\0';
  if (!g_settings.date_weekday) {
    snprintf(line1, l1_len, "%s", date_buf);
  } else if (stack_weekday || g_settings.date_format == DATE_FORMAT_MON_DAY ||
             g_settings.date_format == DATE_FORMAT_DAY_MON ||
             g_settings.date_format == DATE_FORMAT_ROMAN_MON ||
             g_settings.date_format == DATE_FORMAT_ROMAN_BOTH) {
    snprintf(line1, l1_len, "%s", k_wday[wday]);
    snprintf(line2, l2_len, "%s", date_buf);
  } else {
    snprintf(line1, l1_len, "%s %s", k_wday[wday], date_buf);
  }
}

static void draw_calendar_ring(Layer *layer, GContext *ctx, GPoint center, int32_t radius) {
  static const char *const k_mon_init[12] = {
    "J", "F", "M", "A", "M", "J", "J", "A", "S", "O", "N", "D"
  };

  bool has_win = (g_settings.date_layout == DATE_LAYOUT_BOTH);
  int32_t r_month = scale_px(has_win ? 78 : 82, radius, 34);
  int32_t r_day = scale_px(has_win ? 62 : 66, radius, 26);

  int year = g_current_time.tm_year + 1900;
  int cur_mon = clamp_int(g_current_time.tm_mon, 0, 11);
  int total_days = days_in_month(year, cur_mon);
  int cur_day = clamp_int(g_current_time.tm_mday, 1, total_days);

  // 12-month ring with active month badge (drawn before day dots so the badge
  // probe area is completely clear of neighboring dots).
  int ring_size_idx = has_win ? 0 : min_int(g_settings.date_size, 1);
  int32_t px_size = k_date_px[clamp_int(ring_size_idx, 0, 2)];
  GFont font = get_shared_date_font(&s_ring_font, &s_loaded_ring_font_res_id,
                                    s_date_font, s_loaded_date_font_res_id, ring_size_idx);
  if (font) {
    int32_t box_w = px_size + 10;
    int32_t box_h = px_size + 10;
    int32_t badge_r = scale_px(ring_size_idx >= 1 ? 9 : 8, radius, 5);
    int32_t y_bias = 2;
    bool can_probe = !gcolor_equal(g_settings.date_accent_color, g_settings.background_color);

    for (int m = 0; m < 12; m++) {
      int32_t angle = (TRIG_MAX_ANGLE * m) / 12;
      int32_t mx = center.x + div_round(sin_lookup(angle) * r_month, TRIG_MAX_RATIO);
      int32_t my = center.y - div_round(cos_lookup(angle) * r_month, TRIG_MAX_RATIO);
      GRect box = GRect(mx - box_w / 2, my - (px_size / 2) - y_bias, box_w, box_h);

      if (m == cur_mon) {
        bool cache_hit = g_badge_cache_valid &&
                         g_badge_cache.mon == (uint8_t)cur_mon &&
                         g_badge_cache.font == g_settings.date_font &&
                         g_badge_cache.size == (uint8_t)ring_size_idx &&
                         g_badge_cache.bold == g_settings.date_bold &&
                         g_badge_cache.radius == (int16_t)radius;

        // Measure the actual inked bounds once per month/font/size/radius change
        // and persist it so relaunches skip the probe scan completely.
        if (!cache_hit && can_probe) {
          graphics_context_set_text_color(ctx, g_settings.date_accent_color);
          graphics_draw_text(ctx, k_mon_init[m], font, box, GTextOverflowModeTrailingEllipsis,
                             GTextAlignmentCenter, NULL);
          bool is_8bit = false;
          GBitmap *fb = capture_supported_fb(ctx, &is_8bit);
          if (fb) {
            GRect fb_bounds = gbitmap_get_bounds(fb);
            GPoint fb_m = layer_convert_point_to_screen(layer, GPoint(mx, my));
            int32_t scan_r = badge_r + 2;
            int32_t sx0 = max_int(fb_bounds.origin.x, fb_m.x - scan_r);
            int32_t sx1 = min_int(fb_bounds.origin.x + fb_bounds.size.w - 1, fb_m.x + scan_r);
            int32_t sy0 = max_int(fb_bounds.origin.y, fb_m.y - scan_r);
            int32_t sy1 = min_int(fb_bounds.origin.y + fb_bounds.size.h - 1, fb_m.y + scan_r);
            int32_t ix0 = sx1 + 1;
            int32_t ix1 = sx0 - 1;
            int32_t iy0 = sy1 + 1;
            int32_t iy1 = sy0 - 1;
            uint8_t bg_argb = g_settings.background_color.argb;
            bool bg_white = gcolor_equal(g_settings.background_color, GColorWhite);

            for (int32_t y = sy0; y <= sy1; y++) {
              GBitmapDataRowInfo row = gbitmap_get_data_row_info(fb, (uint16_t)y);
              int32_t rx0 = max_int(sx0, row.min_x);
              int32_t rx1 = min_int(sx1, row.max_x);
              for (int32_t x = rx0; x <= rx1; x++) {
                bool inked = is_8bit
                  ? (row.data[x] != bg_argb)
                  : ((((row.data[x >> 3] >> (x & 7)) & 1) != 0) != bg_white);
                if (inked) {
                  if (x < ix0) ix0 = x;
                  if (x > ix1) ix1 = x;
                  if (y < iy0) iy0 = y;
                  if (y > iy1) iy1 = y;
                }
              }
            }
            if (ix0 <= ix1 && iy0 <= iy1) {
              g_badge_cache.shift_x = (int16_t)div_round(fb_m.x * 2 - (ix0 + ix1), 2);
              g_badge_cache.shift_y = (int16_t)div_round(fb_m.y * 2 - (iy0 + iy1), 2);
              g_badge_cache.radius = (int16_t)radius;
              g_badge_cache.mon = (uint8_t)cur_mon;
              g_badge_cache.font = g_settings.date_font;
              g_badge_cache.size = (uint8_t)ring_size_idx;
              g_badge_cache.bold = g_settings.date_bold;
              g_badge_cache_valid = true;
              cache_hit = true;
              save_badge_cache();
            }
            graphics_release_frame_buffer(ctx, fb);
          }
          // Erase probe glyph cleanly before drawing badge
          graphics_context_set_fill_color(ctx, g_settings.background_color);
          graphics_fill_rect(ctx, GRect(mx - badge_r - 2, my - badge_r - 2,
                                        (badge_r + 2) * 2 + 1, (badge_r + 2) * 2 + 1),
                             0, GCornerNone);
        }

        int32_t use_sx = cache_hit ? g_badge_cache.shift_x : 0;
        int32_t use_sy = cache_hit ? g_badge_cache.shift_y : 0;

        graphics_context_set_fill_color(ctx, g_settings.date_accent_color);
        graphics_fill_circle(ctx, GPoint(mx, my), badge_r);
        graphics_context_set_text_color(ctx, g_settings.background_color);
        GRect centered_box = GRect(box.origin.x + use_sx, box.origin.y + use_sy,
                                   box.size.w, box.size.h);
        graphics_draw_text(ctx, k_mon_init[m], font, centered_box, GTextOverflowModeTrailingEllipsis,
                           GTextAlignmentCenter, NULL);
      } else {
        graphics_context_set_text_color(ctx, g_settings.date_color);
        graphics_draw_text(ctx, k_mon_init[m], font, box, GTextOverflowModeTrailingEllipsis,
                           GTextAlignmentCenter, NULL);
      }
    }
  }

  // Subtle 31-day progress ring inside the month ring (batched by color)
  graphics_context_set_fill_color(ctx, g_settings.date_accent_color);
  int32_t cur_dot_r = scale_px(3, radius, 2);
  for (int d = 1; d <= cur_day; d++) {
    int32_t angle = (TRIG_MAX_ANGLE * (d - 1)) / total_days;
    int32_t px = center.x + div_round(sin_lookup(angle) * r_day, TRIG_MAX_RATIO);
    int32_t py = center.y - div_round(cos_lookup(angle) * r_day, TRIG_MAX_RATIO);
    if (d == cur_day) {
      graphics_fill_circle(ctx, GPoint(px, py), cur_dot_r);
    } else if (d % 5 == 0 || d == 1) {
      graphics_fill_circle(ctx, GPoint(px, py), 2);
    } else {
      graphics_fill_rect(ctx, GRect(px - 1, py - 1, 2, 2), 0, GCornerNone);
    }
  }
  if (cur_day < total_days) {
    graphics_context_set_fill_color(ctx, g_settings.date_color);
    for (int d = cur_day + 1; d <= total_days; d++) {
      int32_t angle = (TRIG_MAX_ANGLE * (d - 1)) / total_days;
      int32_t px = center.x + div_round(sin_lookup(angle) * r_day, TRIG_MAX_RATIO);
      int32_t py = center.y - div_round(cos_lookup(angle) * r_day, TRIG_MAX_RATIO);
      if (d % 5 == 0) {
        graphics_fill_circle(ctx, GPoint(px, py), 2);
      } else {
        graphics_fill_rect(ctx, GRect(px - 1, py - 1, 2, 2), 0, GCornerNone);
      }
    }
  }
}

static void draw_date_window(GContext *ctx, GPoint center, int32_t radius, int32_t hand_angle) {
  static const int32_t k_pos_angle[4] = {
    TRIG_MAX_ANGLE / 2,       // Bottom (6 o'clock)
    0,                        // Top (12 o'clock)
    TRIG_MAX_ANGLE / 4,       // Right (3 o'clock)
    (TRIG_MAX_ANGLE * 3) / 4, // Left (9 o'clock)
  };

  int pos = clamp_int(g_settings.date_position, DATE_POS_BOTTOM, DATE_POS_LEFT);
  if (g_settings.date_auto_flip) {
    int32_t diff = abs(hand_angle - k_pos_angle[pos]);
    if (diff > TRIG_MAX_ANGLE / 2) {
      diff = TRIG_MAX_ANGLE - diff;
    }
    if (diff <= (TRIG_MAX_ANGLE * 35) / 360) {
      pos ^= 1; // 0<->1 (bottom<->top), 2<->3 (right<->left)
    }
  }

  bool has_ring = (g_settings.date_layout == DATE_LAYOUT_BOTH);
  int size_idx = clamp_int(g_settings.date_size, NUMERAL_SIZE_SMALL, NUMERAL_SIZE_LARGE);
  if (has_ring && size_idx > 1) {
    size_idx = 1; // Keep text crisp inside the calendar ring
  }
  int32_t px_size = k_date_px[size_idx];
  GFont font = get_shared_date_font(&s_date_font, &s_loaded_date_font_res_id,
                                    s_ring_font, s_loaded_ring_font_res_id, size_idx);
  if (!font) {
    return;
  }

  bool force_stack = has_ring || pos == DATE_POS_RIGHT || pos == DATE_POS_LEFT;
  char line1[24];
  char line2[24];
  format_date_lines(force_stack, line1, sizeof(line1), line2, sizeof(line2));
  bool two_lines = (line2[0] != '\0');

  int32_t r_win;
  if (has_ring) {
    r_win = scale_px(35, radius, 18);
  } else if (pos == DATE_POS_RIGHT || pos == DATE_POS_LEFT) {
    r_win = scale_px(62, radius, 26);
  } else {
    r_win = scale_px(56, radius, 24);
  }

  int32_t wx = center.x;
  int32_t wy = center.y;
  if (pos == DATE_POS_BOTTOM) {
    wy += r_win;
  } else if (pos == DATE_POS_TOP) {
    wy -= r_win;
  } else if (pos == DATE_POS_RIGHT) {
    wx += r_win;
  } else {
    wx -= r_win;
  }

  char combined[52];
  if (two_lines) {
    snprintf(combined, sizeof(combined), "%s\n%s", line1, line2);
  } else {
    snprintf(combined, sizeof(combined), "%s", line1);
  }

  GSize text_sz = graphics_text_layout_get_content_size(
    combined, font, GRect(0, 0, radius * 2, radius),
    GTextOverflowModeWordWrap, GTextAlignmentCenter);

  int32_t pad_x = scale_px(6, radius, 3);
  int32_t pad_y = scale_px(4, radius, 2);
  int32_t top_trim = (px_size >= 18) ? 5 : ((px_size >= 14) ? 4 : 3);
  int32_t box_w = text_sz.w + pad_x * 2;
  int32_t box_h = text_sz.h - ((px_size >= 18) ? 3 : ((px_size >= 14) ? 2 : 1)) + pad_y * 2;
  if (box_h < px_size + pad_y * 2) {
    box_h = px_size + pad_y * 2;
  }
  GRect box = GRect(wx - box_w / 2, wy - box_h / 2, box_w, box_h);

  DateStyle style = (DateStyle)g_settings.date_style;
  if (style == DATE_STYLE_BOXED) {
    graphics_context_set_fill_color(ctx, g_settings.background_color);
    graphics_fill_rect(ctx, box, 3, GCornersAll);
    graphics_context_set_stroke_color(ctx, g_settings.date_accent_color);
    graphics_context_set_stroke_width(ctx, 1);
    graphics_draw_round_rect(ctx, box, 3);
    graphics_context_set_text_color(ctx, g_settings.date_color);
  } else if (style == DATE_STYLE_INVERTED) {
    graphics_context_set_fill_color(ctx, g_settings.date_color);
    graphics_fill_rect(ctx, box, 3, GCornersAll);
    graphics_context_set_text_color(ctx, g_settings.background_color);
  } else {
    graphics_context_set_text_color(ctx, g_settings.date_color);
  }

  GRect text_rect = GRect(box.origin.x, wy - (text_sz.h / 2) - top_trim,
                          box.size.w, text_sz.h + top_trim + 4);
  graphics_draw_text(ctx, combined, font, text_rect,
                     GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
}

static void draw_dial_markers(Layer *layer, GContext *ctx, GRect dial_bounds, GPoint center, int32_t radius) {
  if (g_settings.dial_style == DIAL_STYLE_ROMAN) {
    draw_roman_numerals(layer, ctx, center, radius, false);
  } else if (g_settings.dial_style == DIAL_STYLE_NUMBERS) {
    draw_arabic_numbers(ctx, center, radius);
  } else if (g_settings.dial_style == DIAL_STYLE_CARDINAL_NUMBERS) {
    if (g_settings.cardinal_style == CARDINAL_STYLE_ROMAN) {
      draw_ticks(ctx, dial_bounds, radius, true);
      draw_roman_numerals(layer, ctx, center, radius, true);
    } else {
      draw_cardinal_numbers(ctx, dial_bounds, center, radius);
    }
  } else {
    draw_ticks(ctx, dial_bounds, radius, false);
  }
}

static void draw_line_hand(GContext *ctx, GPoint center, int32_t hand_angle,
                           int32_t tip_len, int32_t tail_len, int32_t width) {
  int32_t sin_a = sin_lookup(hand_angle);
  int32_t cos_a = cos_lookup(hand_angle);

  GPoint hand_tip = {
    .x = center.x + (sin_a * tip_len / TRIG_MAX_RATIO),
    .y = center.y - (cos_a * tip_len / TRIG_MAX_RATIO),
  };

  graphics_context_set_stroke_color(ctx, g_settings.hand_color);
  graphics_context_set_stroke_width(ctx, (uint8_t)width);
  graphics_draw_line(ctx, center, hand_tip);

  if (tail_len > 0) {
    GPoint hand_tail = {
      .x = center.x - (sin_a * tail_len / TRIG_MAX_RATIO),
      .y = center.y + (cos_a * tail_len / TRIG_MAX_RATIO),
    };
    graphics_draw_line(ctx, center, hand_tail);
  }
}

static void draw_polygon_hand_fallback(GContext *ctx, GPoint center, int32_t hand_angle,
                                       int32_t tip_len, int32_t tail_len, int32_t width,
                                       HandShape shape) {
  GPoint points[8];
  uint32_t num_points = 0;

  if (shape == HAND_SHAPE_TAPERED) {
    int32_t half_w = max_int(1, width / 2);
    points[num_points++] = GPoint(0, -tip_len);
    points[num_points++] = GPoint(half_w, 0);
    if (tail_len > 0) {
      points[num_points++] = GPoint(half_w, tail_len);
      points[num_points++] = GPoint(-half_w, tail_len);
    }
    points[num_points++] = GPoint(-half_w, 0);
  } else if (shape == HAND_SHAPE_SWORD) {
    int32_t belly_hw = max_int(2, (width + 1) / 2);
    int32_t waist_hw = max_int(1, belly_hw / 2);
    int32_t shoulder_y = max_int(4, (tip_len * 35) / 100);
    points[num_points++] = GPoint(0, -tip_len);
    points[num_points++] = GPoint(belly_hw, -shoulder_y);
    points[num_points++] = GPoint(waist_hw, 0);
    if (tail_len > 0) {
      points[num_points++] = GPoint(0, tail_len);
    }
    points[num_points++] = GPoint(-waist_hw, 0);
    points[num_points++] = GPoint(-belly_hw, -shoulder_y);
  } else {
    // HAND_SHAPE_ARROW
    int32_t shaft_hw = max_int(1, width / 2);
    int32_t head_hw = max_int(shaft_hw + 3, width);
    int32_t head_len = min_int(tip_len / 2, max_int(8, head_hw * 2));
    int32_t neck_y = tip_len - head_len;
    points[num_points++] = GPoint(0, -tip_len);
    points[num_points++] = GPoint(head_hw, -neck_y);
    points[num_points++] = GPoint(shaft_hw, -neck_y);
    points[num_points++] = GPoint(shaft_hw, tail_len);
    points[num_points++] = GPoint(-shaft_hw, tail_len);
    points[num_points++] = GPoint(-shaft_hw, -neck_y);
    points[num_points++] = GPoint(-head_hw, -neck_y);
  }

  GPath hand_path = {
    .num_points = num_points,
    .points = points,
    .rotation = 0,
    .offset = GPointZero,
  };
  gpath_rotate_to(&hand_path, hand_angle);
  gpath_move_to(&hand_path, center);
  graphics_context_set_fill_color(ctx, g_settings.hand_color);
  gpath_draw_filled(ctx, &hand_path);
}

typedef struct {
  HandShape shape;
  int32_t tip_128;
  int32_t tail_128;
  int32_t half_w_128;
  int32_t max_hw_128;
  // Sword parameters
  int32_t belly_hw_128;
  int32_t waist_hw_128;
  int32_t shoulder_128;
  // Arrow parameters
  int32_t head_hw_128;
  int32_t head_len_128;
  int32_t neck_128;
} HandShapeParams;

static bool hand_sample_inside(int32_t u, int32_t v, const HandShapeParams *p) {
  if (v < -p->tip_128 || v > p->tail_128) {
    return false;
  }
  int32_t abs_u = (u < 0) ? -u : u;
  if (abs_u > p->max_hw_128) {
    return false;
  }

  if (p->shape == HAND_SHAPE_TAPERED) {
    if (v <= 0) {
      return abs_u * p->tip_128 <= p->half_w_128 * (v + p->tip_128);
    }
    return abs_u <= p->half_w_128;
  }

  if (p->shape == HAND_SHAPE_SWORD) {
    if (v <= -p->shoulder_128) {
      return abs_u * (p->tip_128 - p->shoulder_128) <= p->belly_hw_128 * (v + p->tip_128);
    }
    if (v <= 0) {
      return abs_u * p->shoulder_128 <=
             (p->waist_hw_128 * p->shoulder_128 + (p->belly_hw_128 - p->waist_hw_128) * (-v));
    }
    if (p->tail_128 > 0) {
      return abs_u * p->tail_128 <= p->waist_hw_128 * (p->tail_128 - v);
    }
    return false;
  }

  // HAND_SHAPE_ARROW
  if (v < -p->neck_128) {
    return abs_u * p->head_len_128 <= p->head_hw_128 * (v + p->tip_128);
  }
  return abs_u <= p->half_w_128;
}

static bool hand_pixel_solid(int32_t abs_u0, int32_t v0, const HandShapeParams *p) {
  static const int32_t margin = 76;
  int32_t u_hi = abs_u0 + margin;
  if (!hand_sample_inside(u_hi, v0 - margin, p) ||
      !hand_sample_inside(u_hi, v0 + margin, p)) {
    return false;
  }
  if (p->shape == HAND_SHAPE_SWORD && v0 - margin < 0 && v0 + margin > 0) {
    return hand_sample_inside(u_hi, 0, p);
  }
  return true;
}

static bool hand_pixel_empty(int32_t abs_u0, int32_t v0, const HandShapeParams *p) {
  static const int32_t margin = 76;
  int32_t v_lo = v0 - margin;
  int32_t v_hi = v0 + margin;
  if (v_hi < -p->tip_128 || v_lo > p->tail_128) {
    return true;
  }
  int32_t u_lo = (abs_u0 > margin) ? (abs_u0 - margin) : 0;
  if (u_lo > p->max_hw_128) {
    return true;
  }
  if (hand_sample_inside(u_lo, v_lo, p) || hand_sample_inside(u_lo, v_hi, p)) {
    return false;
  }
  if (p->shape == HAND_SHAPE_SWORD) {
    if (v_lo < -p->shoulder_128 && v_hi > -p->shoulder_128 &&
        hand_sample_inside(u_lo, -p->shoulder_128, p)) {
      return false;
    }
    if (v_lo < 0 && v_hi > 0 && hand_sample_inside(u_lo, 0, p)) {
      return false;
    }
  } else if (p->shape == HAND_SHAPE_ARROW) {
    if (v_lo < -p->neck_128 && v_hi > -p->neck_128 &&
        hand_sample_inside(u_lo, -p->neck_128 - 1, p)) {
      return false;
    }
  }
  return true;
}

// Rasterize polygonal hands in exact rotated hand-local coordinates with 4x4
// supersampling so edges (especially short back edges) never slant from
// GPath integer vertex snapping.
static bool draw_subpixel_hand(Layer *layer, GContext *ctx, GPoint center, int32_t hand_angle,
                               int32_t tip_len, int32_t tail_len, int32_t width,
                               HandShape shape) {
  bool is_8bit = false;
  GBitmap *fb = capture_supported_fb(ctx, &is_8bit);
  if (!fb) {
    return false;
  }

  HandShapeParams p = {
    .shape = shape,
    .tip_128 = tip_len * 128,
    .tail_128 = tail_len * 128,
    .half_w_128 = max_int(64, (width * 128) / 2),
  };

  if (shape == HAND_SHAPE_TAPERED) {
    p.max_hw_128 = p.half_w_128;
  } else if (shape == HAND_SHAPE_SWORD) {
    p.belly_hw_128 = max_int(256, ((width + 1) * 128) / 2);
    p.waist_hw_128 = max_int(128, p.belly_hw_128 / 2);
    p.shoulder_128 = max_int(4 * 128, (p.tip_128 * 35) / 100);
    p.max_hw_128 = p.belly_hw_128;
  } else {
    // HAND_SHAPE_ARROW
    int32_t head_hw_px = max_int((width / 2) + 3, width);
    int32_t head_len_px = min_int(tip_len / 2, max_int(8, head_hw_px * 2));
    p.head_hw_128 = head_hw_px * 128;
    p.head_len_128 = head_len_px * 128;
    p.neck_128 = p.tip_128 - p.head_len_128;
    p.max_hw_128 = p.head_hw_128;
  }

  int32_t sin_a = sin_lookup(hand_angle);
  int32_t cos_a = cos_lookup(hand_angle);
  GPoint fb_center = layer_convert_point_to_screen(layer, center);

  // Bounding box from transformed hand extents (+2px padding for AA)
  int32_t max_hw_px = (p.max_hw_128 + 127) / 128;
  int32_t ext_x = (abs(max_hw_px * cos_a) + abs(max_int(tip_len, tail_len) * sin_a)) / TRIG_MAX_RATIO + 2;
  int32_t ext_y = (abs(max_hw_px * sin_a) + abs(max_int(tip_len, tail_len) * cos_a)) / TRIG_MAX_RATIO + 2;

  GRect fb_bounds = gbitmap_get_bounds(fb);
  int32_t min_x = max_int(fb_bounds.origin.x, fb_center.x - ext_x);
  int32_t max_x = min_int(fb_bounds.origin.x + fb_bounds.size.w - 1, fb_center.x + ext_x);
  int32_t min_y = max_int(fb_bounds.origin.y, fb_center.y - ext_y);
  int32_t max_y = min_int(fb_bounds.origin.y + fb_bounds.size.h - 1, fb_center.y + ext_y);

  static const int32_t sub_off[4] = {-3, -1, 1, 3};
  GColor8 src = g_settings.hand_color;
  bool bw_white = gcolor_equal(src, GColorWhite);

  int32_t half_w_bound_fp = (max_hw_px + 2) * TRIG_MAX_RATIO;
  int32_t tip_bound_fp = (tip_len + 2) * TRIG_MAX_RATIO;
  int32_t tail_bound_fp = (tail_len + 2) * TRIG_MAX_RATIO;

  for (int32_t y = min_y; y <= max_y; y++) {
    GBitmapDataRowInfo row_info = gbitmap_get_data_row_info(fb, (uint16_t)y);
    int32_t row_min_x = max_int(min_x, row_info.min_x);
    int32_t row_max_x = min_int(max_x, row_info.max_x);
    int32_t dy = y - fb_center.y;

    // Intersect row bounds with the rotated hand's horizontal span so diagonal
    // hands skip empty bounding-box corners.
    int32_t dx_lo = row_min_x - fb_center.x;
    int32_t dx_hi = row_max_x - fb_center.x;
    if (cos_a != 0) {
      int32_t rhs0 = -half_w_bound_fp - dy * sin_a;
      int32_t rhs1 = half_w_bound_fp - dy * sin_a;
      int32_t a = rhs0 / cos_a;
      int32_t b = rhs1 / cos_a;
      int32_t c_lo = min_int(a, b) - 1;
      int32_t c_hi = max_int(a, b) + 1;
      if (c_lo > dx_lo) dx_lo = c_lo;
      if (c_hi < dx_hi) dx_hi = c_hi;
    }
    if (sin_a != 0) {
      int32_t rhs0 = dy * cos_a - tail_bound_fp;
      int32_t rhs1 = dy * cos_a + tip_bound_fp;
      int32_t a = rhs0 / sin_a;
      int32_t b = rhs1 / sin_a;
      int32_t s_lo = min_int(a, b) - 1;
      int32_t s_hi = max_int(a, b) + 1;
      if (s_lo > dx_lo) dx_lo = s_lo;
      if (s_hi < dx_hi) dx_hi = s_hi;
    }
    if (dx_lo > dx_hi) {
      continue;
    }

    row_min_x = fb_center.x + dx_lo;
    row_max_x = fb_center.x + dx_hi;
    int32_t dx_start = dx_lo;
    int32_t u_fp = dx_start * cos_a + dy * sin_a;
    int32_t v_fp = -dx_start * sin_a + dy * cos_a;
    int32_t dy8_base = dy * 8;

    for (int32_t x = row_min_x; x <= row_max_x; x++, u_fp += cos_a, v_fp -= sin_a) {
      int32_t u0 = u_fp >> 9;
      int32_t v0 = v_fp >> 9;

      // Quick reject outside 1px margin
      if (v0 < -p.tip_128 - 96 || v0 > p.tail_128 + 96) {
        continue;
      }
      int32_t abs_u0 = (u0 < 0) ? -u0 : u0;
      if (abs_u0 > p.max_hw_128 + 96) {
        continue;
      }

      int32_t cov;
      if (hand_pixel_solid(abs_u0, v0, &p)) {
        cov = 16;
      } else if (hand_pixel_empty(abs_u0, v0, &p)) {
        continue;
      } else {
        cov = 0;
        int32_t dx8_base = (x - fb_center.x) * 8;
        int32_t dx8_cos0 = (dx8_base + sub_off[0]) * cos_a;
        int32_t dx8_sin0 = (dx8_base + sub_off[0]) * sin_a;
        int32_t step_cos = 2 * cos_a;
        int32_t step_sin = 2 * sin_a;
        for (int sy = 0; sy < 4; sy++) {
          int32_t dy8 = dy8_base + sub_off[sy];
          int32_t dy8_sin = dy8 * sin_a;
          int32_t dy8_cos = dy8 * cos_a;
          int32_t u_acc = dx8_cos0 + dy8_sin;
          int32_t v_acc = -dx8_sin0 + dy8_cos;
          for (int sx = 0; sx < 4; sx++, u_acc += step_cos, v_acc -= step_sin) {
            if (hand_sample_inside(u_acc >> 12, v_acc >> 12, &p)) {
              cov++;
            }
          }
        }
      }

      if (cov == 0) {
        continue;
      }

      blend_fb_pixel(row_info, x, src, cov, is_8bit, bw_white);
    }
  }

  graphics_release_frame_buffer(ctx, fb);
  return true;
}

static void draw_hand(Layer *layer, GContext *ctx, GPoint center, int32_t radius,
                      int32_t hand_angle) {
  int32_t tip_len = max_int(10, (radius * g_settings.hand_length_pct) / 100);
  int32_t tail_len = (radius * g_settings.hand_tail_pct) / 100;
  int32_t width = scale_px(g_settings.hand_width, radius, 1);

  if (g_settings.hand_shape == HAND_SHAPE_LINE) {
    draw_line_hand(ctx, center, hand_angle, tip_len, tail_len, width);
  } else if (!draw_subpixel_hand(layer, ctx, center, hand_angle, tip_len, tail_len, width,
                                 (HandShape)g_settings.hand_shape)) {
    draw_polygon_hand_fallback(ctx, center, hand_angle, tip_len, tail_len, width,
                               (HandShape)g_settings.hand_shape);
  }
}

static void draw_center_ring(GContext *ctx, GPoint center, int32_t radius) {
  int32_t outer_r = scale_px(6, radius, 4);
  int32_t inner_r = scale_px(2, radius, 1);

  graphics_context_set_fill_color(ctx, g_settings.center_ring_color);
  graphics_fill_circle(ctx, center, outer_r);
  graphics_context_set_fill_color(ctx, g_settings.background_color);
  graphics_fill_circle(ctx, center, inner_r);
}

static void canvas_update_proc(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  GPoint center = grect_center_point(&bounds);
  int32_t min_dim = min_int(bounds.size.w, bounds.size.h);
  int32_t radius = min_dim / 2;
  GRect dial_bounds = GRect(center.x - radius, center.y - radius, radius * 2, radius * 2);

  // Fill background
  graphics_context_set_fill_color(ctx, g_settings.background_color);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);

  graphics_context_set_antialiased(ctx, true);

  draw_dial_markers(layer, ctx, dial_bounds, center, radius);

  // Compute 24-hour hand angle (1440 minutes per full rotation)
  int now_min = g_current_time.tm_hour * 60 + g_current_time.tm_min;
  int shifted_min;
  if (g_settings.dial_mode == DIAL_MODE_MIDNIGHT_TOP) {
    shifted_min = now_min % 1440;
  } else if (g_settings.dial_mode == DIAL_MODE_ORA_ITALICA) {
    ensure_sunset_current();
    int day_start_min = g_sunset_cache.sunset_min;
    if (g_settings.ora_italica_avemaria) {
      day_start_min = (day_start_min + 30) % 1440;
    }
    shifted_min = (now_min - day_start_min + 360 + 1440) % 1440;
  } else {
    shifted_min = (now_min + 720) % 1440;
  }
  int32_t hand_angle = (TRIG_MAX_ANGLE * shifted_min) / 1440;

  if (g_settings.date_layout == DATE_LAYOUT_RING || g_settings.date_layout == DATE_LAYOUT_BOTH) {
    draw_calendar_ring(layer, ctx, center, radius);
  }
  if (g_settings.date_layout == DATE_LAYOUT_WINDOW || g_settings.date_layout == DATE_LAYOUT_BOTH) {
    draw_date_window(ctx, center, radius, hand_angle);
  }

  draw_hand(layer, ctx, center, radius, hand_angle);
  draw_center_ring(ctx, center, radius);
}

static void main_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);

  s_canvas_layer = layer_create(bounds);
  layer_set_update_proc(s_canvas_layer, canvas_update_proc);
  layer_add_child(window_layer, s_canvas_layer);
}

static void main_window_unload(Window *window) {
  layer_destroy(s_canvas_layer);
}

static void init(void) {
  load_settings();
  load_badge_cache();
  load_sunset_cache();

#ifdef DEBUG_FAST_FORWARD
  time_t now = time(NULL);
  g_current_time = *localtime(&now);
  g_current_time.tm_hour = s_debug_minutes / 60;
  g_current_time.tm_min = s_debug_minutes % 60;
#else // DEBUG_FAST_FORWARD
  time_t temp = time(NULL);
  g_current_time = *localtime(&temp);
#endif // DEBUG_FAST_FORWARD

  s_main_window = window_create();
  window_set_window_handlers(s_main_window, (WindowHandlers){
    .load = main_window_load,
    .unload = main_window_unload,
  });
  window_stack_push(s_main_window, false);

  app_message_register_inbox_received(inbox_received_handler);
  app_message_open(512, 128);

#ifdef DEBUG_FAST_FORWARD
  schedule_debug_timer();
#else // DEBUG_FAST_FORWARD
  configure_tick_timer();
#endif // DEBUG_FAST_FORWARD
}

static void deinit(void) {
#ifdef DEBUG_FAST_FORWARD
  if (s_debug_timer) {
    app_timer_cancel(s_debug_timer);
  }
#else
  cancel_update_timer();
  tick_timer_service_unsubscribe();
#endif // DEBUG_FAST_FORWARD
  unload_font_slot(&s_custom_font, &s_loaded_font_res_id);
  unload_font_slot(&s_date_font, &s_loaded_date_font_res_id);
  unload_font_slot(&s_ring_font, &s_loaded_ring_font_res_id);
  window_destroy(s_main_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
