#include "app_state.h"
#include "roman.h"

// Fixed-point 1/16 px Roman numeral segments (pure integer math; gabbro has no FPU).
#define ROMAN_FP 16

typedef struct {
  int32_t x0, y0, x1, y1;
  int32_t dx, dy, len_sq;
  uint32_t inv_len_sq_q24;
  int32_t min_x, max_x, min_y, max_y;
} RomanSeg;

typedef struct {
  int32_t cx_fp;
  int32_t cy_fp;
  int32_t num_r_fp;
  int32_t slot_ang;
  int32_t slot_sin;
  int32_t slot_cos;
  int32_t spoke_sin;
  int32_t spoke_cos;
  int32_t half_h_fp;
  int32_t w_vx_fp;
  int32_t serif_half_fp;
  int32_t outer_r_fp;
  bool is_spoke;
  bool is_serif;
} RomanSlotCtx;

static int32_t scale_fp(int32_t ref_px_16, int32_t radius, int32_t min_fp) {
  int32_t scaled = div_round(ref_px_16 * radius, REF_DIAL_RADIUS);
  return max_int(scaled, min_fp);
}

static void roman_glyph_point_fp(const RomanSlotCtx *rc, int32_t u_fp, int32_t v_fp,
                                 int32_t *out_x, int32_t *out_y) {
  if (rc->is_spoke) {
    int32_t ax = rc->cx_fp + div_round(rc->slot_sin * rc->num_r_fp, TRIG_MAX_RATIO);
    int32_t ay = rc->cy_fp - div_round(rc->slot_cos * rc->num_r_fp, TRIG_MAX_RATIO);
    *out_x = ax + div_round(u_fp * rc->spoke_cos - v_fp * rc->spoke_sin, TRIG_MAX_RATIO);
    *out_y = ay + div_round(u_fp * rc->spoke_sin + v_fp * rc->spoke_cos, TRIG_MAX_RATIO);
  } else {
    int32_t theta = rc->slot_ang + div_round(u_fp * 10430, rc->num_r_fp);
    int32_t r_fp = rc->num_r_fp - v_fp;
    *out_x = rc->cx_fp + div_round(r_fp * sin_lookup(theta), TRIG_MAX_RATIO);
    *out_y = rc->cy_fp - div_round(r_fp * cos_lookup(theta), TRIG_MAX_RATIO);
  }
}

static void init_roman_seg(RomanSeg *s, int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                           int32_t outer_r_fp) {
  s->x0 = x0;
  s->y0 = y0;
  s->x1 = x1;
  s->y1 = y1;
  s->dx = x1 - x0;
  s->dy = y1 - y0;
  s->len_sq = s->dx * s->dx + s->dy * s->dy;
  s->inv_len_sq_q24 = (s->len_sq > 0) ? (uint32_t)((1U << 24) / (uint32_t)s->len_sq) : 0;
  s->min_x = min_int(x0, x1) - outer_r_fp;
  s->max_x = max_int(x0, x1) + outer_r_fp;
  s->min_y = min_int(y0, y1) - outer_r_fp;
  s->max_y = max_int(y0, y1) + outer_r_fp;
}

static void add_roman_seg(RomanSeg *segs, int *count, const RomanSlotCtx *rc,
                          int32_t u0, int32_t v0, int32_t u1, int32_t v1) {
  int32_t x0, y0, x1, y1;
  roman_glyph_point_fp(rc, u0, v0, &x0, &y0);
  roman_glyph_point_fp(rc, u1, v1, &x1, &y1);
  init_roman_seg(&segs[(*count)++], x0, y0, x1, y1, rc->outer_r_fp);
}

static void add_roman_serif_seg(RomanSeg *segs, int *count, const RomanSlotCtx *rc,
                                int32_t u_fp, int32_t v_fp) {
  add_roman_seg(segs, count, rc,
                u_fp - rc->serif_half_fp, v_fp,
                u_fp + rc->serif_half_fp, v_fp);
}

static int build_roman_glyph_segs(RomanSeg segs[6], const RomanSlotCtx *rc,
                                  char ch, int32_t u_fp) {
  int seg_count = 0;
  int32_t hh = rc->half_h_fp;
  int32_t w = rc->w_vx_fp;

  if (ch == 'I') {
    add_roman_seg(segs, &seg_count, rc, u_fp, -hh, u_fp, hh);
    if (rc->is_serif) {
      add_roman_serif_seg(segs, &seg_count, rc, u_fp, -hh);
      add_roman_serif_seg(segs, &seg_count, rc, u_fp, hh);
    }
  } else if (ch == 'V') {
    add_roman_seg(segs, &seg_count, rc, u_fp, -hh, u_fp + (w / 2), hh);
    add_roman_seg(segs, &seg_count, rc, u_fp + (w / 2), hh, u_fp + w, -hh);
    if (rc->is_serif) {
      add_roman_serif_seg(segs, &seg_count, rc, u_fp, -hh);
      add_roman_serif_seg(segs, &seg_count, rc, u_fp + w, -hh);
    }
  } else {
    // 'X'
    add_roman_seg(segs, &seg_count, rc, u_fp, -hh, u_fp + w, hh);
    add_roman_seg(segs, &seg_count, rc, u_fp + w, -hh, u_fp, hh);
    if (rc->is_serif) {
      add_roman_serif_seg(segs, &seg_count, rc, u_fp, -hh);
      add_roman_serif_seg(segs, &seg_count, rc, u_fp + w, -hh);
      add_roman_serif_seg(segs, &seg_count, rc, u_fp, hh);
      add_roman_serif_seg(segs, &seg_count, rc, u_fp + w, hh);
    }
  }
  return seg_count;
}

static int32_t dist_sq_to_segment_fp(int32_t px, int32_t py, const RomanSeg *s) {
  int32_t qx, qy;
  if (s->len_sq <= 0) {
    qx = s->x0 - px;
    qy = s->y0 - py;
  } else {
    int32_t dot = (px - s->x0) * s->dx + (py - s->y0) * s->dy;
    if (dot <= 0) {
      qx = s->x0 - px;
      qy = s->y0 - py;
    } else if (dot >= s->len_sq) {
      qx = s->x1 - px;
      qy = s->y1 - py;
    } else {
      int32_t t_256 = (int32_t)(((int64_t)dot * s->inv_len_sq_q24) >> 16);
      qx = s->x0 + ((t_256 * s->dx + 128) >> 8) - px;
      qy = s->y0 + ((t_256 * s->dy + 128) >> 8) - py;
    }
  }
  return qx * qx + qy * qy;
}

void blend_fb_pixel(GBitmapDataRowInfo row_info, int32_t x, GColor8 src,
                    int32_t cov, bool is_8bit, bool bw_white) {
  if (is_8bit) {
    if (cov >= 16) {
      row_info.data[x] = src.argb;
    } else {
      GColor8 dst = { .argb = row_info.data[x] };
      GColor8 out = {
        .a = 3,
        .r = (uint8_t)((dst.r * (16 - cov) + src.r * cov + 8) >> 4),
        .g = (uint8_t)((dst.g * (16 - cov) + src.g * cov + 8) >> 4),
        .b = (uint8_t)((dst.b * (16 - cov) + src.b * cov + 8) >> 4),
      };
      row_info.data[x] = out.argb;
    }
  } else if (cov >= 8) {
    uint8_t mask = (uint8_t)(1 << (x & 7));
    if (bw_white) {
      row_info.data[x >> 3] |= mask;
    } else {
      row_info.data[x >> 3] &= (uint8_t)(~mask);
    }
  }
}

static void rasterize_roman_segs(GBitmap *fb, GRect fb_bounds, const RomanSeg *segs,
                                 int seg_count, int32_t outer_r_fp,
                                 const int32_t cov_thresh_sq[16], GColor8 src,
                                 bool is_8bit, bool bw_white) {
  int32_t fx0 = segs[0].min_x;
  int32_t fx1 = segs[0].max_x;
  int32_t fy0 = segs[0].min_y;
  int32_t fy1 = segs[0].max_y;
  for (int i = 1; i < seg_count; i++) {
    if (segs[i].min_x < fx0) fx0 = segs[i].min_x;
    if (segs[i].max_x > fx1) fx1 = segs[i].max_x;
    if (segs[i].min_y < fy0) fy0 = segs[i].min_y;
    if (segs[i].max_y > fy1) fy1 = segs[i].max_y;
  }

  int32_t min_x = max_int(fb_bounds.origin.x, fx0 >> 4);
  int32_t max_x = min_int(fb_bounds.origin.x + fb_bounds.size.w - 1, (fx1 + 15) >> 4);
  int32_t min_y = max_int(fb_bounds.origin.y, fy0 >> 4);
  int32_t max_y = min_int(fb_bounds.origin.y + fb_bounds.size.h - 1, (fy1 + 15) >> 4);
  int32_t outer_sq = outer_r_fp * outer_r_fp;

  for (int32_t y = min_y; y <= max_y; y++) {
    GBitmapDataRowInfo row_info = gbitmap_get_data_row_info(fb, (uint16_t)y);
    int32_t row_min_x = max_int(min_x, row_info.min_x);
    int32_t row_max_x = min_int(max_x, row_info.max_x);
    int32_t py = y * ROMAN_FP;

    for (int32_t x = row_min_x; x <= row_max_x; x++) {
      int32_t px = x * ROMAN_FP;
      int32_t min_d_sq = outer_sq;
      for (int i = 0; i < seg_count; i++) {
        const RomanSeg *s = &segs[i];
        if (px < s->min_x || px > s->max_x || py < s->min_y || py > s->max_y) {
          continue;
        }
        int32_t d_sq = dist_sq_to_segment_fp(px, py, s);
        if (d_sq < min_d_sq) {
          min_d_sq = d_sq;
        }
      }
      if (min_d_sq > cov_thresh_sq[0]) {
        continue;
      }

      int32_t cov;
      if (min_d_sq <= cov_thresh_sq[15]) {
        cov = 16;
      } else {
        // Binary search descending threshold table (cov_thresh_sq[c-1] = (outer - c)^2)
        int lo = 0;
        int hi = 15;
        while (lo + 1 < hi) {
          int mid = (lo + hi) >> 1;
          if (min_d_sq <= cov_thresh_sq[mid]) {
            lo = mid;
          } else {
            hi = mid;
          }
        }
        cov = lo + 1;
      }
      blend_fb_pixel(row_info, x, src, cov, is_8bit, bw_white);
    }
  }
}

void draw_roman_numerals(Layer *layer, GContext *ctx, GPoint center,
                         int32_t radius, bool cardinal_only) {
  static const char *const k_roman[24] = {
    "I", "II", "III", "IV", "V", "VI", "VII", "VIII",
    "IX", "X", "XI", "XII", "XIII", "XIV", "XV", "XVI",
    "XVII", "XVIII", "XIX", "XX", "XXI", "XXII", "XXIII", "XXIV"
  };

  bool is_spoke = (g_settings.roman_radial != 0);
  NumeralFont font_style = (NumeralFont)g_settings.numeral_font;
  NumeralSize size_style = (NumeralSize)g_settings.numeral_size;
  bool is_bold = (g_settings.numeral_bold != 0);
  bool is_serif = (font_style == NUMERAL_FONT_SERIF);
  bool is_mono = (font_style == NUMERAL_FONT_MONO);
  int slot_step = cardinal_only ? 6 : 1;

  int32_t one_px_fp = scale_fp(ROMAN_FP, radius, 0);
  int32_t base_r_px = cardinal_only ? (is_spoke ? ((size_style == NUMERAL_SIZE_LARGE) ? 109 : 113) : 115)
                                    : (is_spoke ? 111 : 115);
  int32_t num_r_fp = scale_fp(base_r_px * ROMAN_FP, radius, 48 * ROMAN_FP);
  int32_t half_h_fp;
  int32_t w_vx_fp;
  int32_t gap_fp;
  if (size_style == NUMERAL_SIZE_SMALL) {
    half_h_fp = scale_fp(4 * ROMAN_FP, radius, 2 * ROMAN_FP);
    w_vx_fp = scale_fp((cardinal_only ? 5 : 4) * ROMAN_FP, radius, 2 * ROMAN_FP);
    gap_fp = scale_fp(2 * ROMAN_FP, radius, 1 * ROMAN_FP);
  } else if (size_style == NUMERAL_SIZE_LARGE) {
    half_h_fp = scale_fp((cardinal_only ? 6 : 5) * ROMAN_FP, radius, 3 * ROMAN_FP);
    w_vx_fp = scale_fp((cardinal_only ? 7 : 6) * ROMAN_FP, radius, 3 * ROMAN_FP);
    gap_fp = scale_fp(3 * ROMAN_FP, radius, 2 * ROMAN_FP);
  } else {
    half_h_fp = scale_fp((cardinal_only ? 5 : 4) * ROMAN_FP, radius, 3 * ROMAN_FP);
    w_vx_fp = scale_fp((cardinal_only ? 6 : 5) * ROMAN_FP, radius, 3 * ROMAN_FP);
    gap_fp = scale_fp(((cardinal_only || is_spoke) ? 3 : 2) * ROMAN_FP, radius, 1 * ROMAN_FP);
  }

  if (is_serif) {
    gap_fp = max_int(gap_fp, scale_fp(3 * ROMAN_FP, radius, 2 * ROMAN_FP));
  }
  if (is_mono) {
    w_vx_fp = max_int(w_vx_fp - one_px_fp, scale_fp(3 * ROMAN_FP, radius, 2 * ROMAN_FP));
  }
  if (is_bold) {
    gap_fp += one_px_fp;
  }
  int32_t serif_half_fp = is_serif ? scale_fp(ROMAN_FP, radius, 12) : 0;
  int32_t stroke_w_fp = is_bold ? scale_fp(29, radius, 24) : ROMAN_FP; // ~1.8px bold, 1.0px regular
  int32_t half_sw_fp = stroke_w_fp >> 1;
  int32_t outer_r_fp = half_sw_fp + (ROMAN_FP >> 1);

  // Precompute squared-distance AA coverage thresholds (no sqrtf in inner loop)
  int32_t cov_thresh_sq[16];
  for (int c = 1; c <= 16; c++) {
    int32_t r_c = outer_r_fp - c;
    cov_thresh_sq[c - 1] = (r_c > 0) ? (r_c * r_c) : 0;
  }

  // Uniform auto-fit in 24h rim mode so wide numerals (XXIV, XVIII) never overlap
  if (!cardinal_only && !is_spoke) {
    int32_t inner_r_fp = max_int(num_r_fp - half_h_fp - half_sw_fp, ROMAN_FP);
    int32_t slot_arc_fp = (inner_r_fp * 2618) / 10000; // 2*pi/24 ≈ 0.2618 rad
    int32_t min_margin_fp = scale_fp(3 * ROMAN_FP, radius, 2 * ROMAN_FP);
    int32_t max_w_fp = max_int(slot_arc_fp - min_margin_fp, 8 * ROMAN_FP);
    int32_t serif_pad_fp = is_serif ? (serif_half_fp * 2) : 0;
    int32_t min_w_fp = scale_fp(3 * ROMAN_FP, radius, 2 * ROMAN_FP);
    int32_t min_g_fp = scale_fp(2 * ROMAN_FP, radius, 24);
    int32_t step_fp = max_int(1, scale_fp(4, radius, 1)); // 0.25 px steps
    while (max_int(3 * w_vx_fp + 3 * gap_fp, 2 * w_vx_fp + 4 * gap_fp) + stroke_w_fp + serif_pad_fp > max_w_fp &&
           (gap_fp > min_g_fp || w_vx_fp > min_w_fp)) {
      if (gap_fp > w_vx_fp - one_px_fp && gap_fp > min_g_fp) {
        gap_fp = max_int(min_g_fp, gap_fp - step_fp);
      } else if (w_vx_fp > min_w_fp) {
        w_vx_fp = max_int(min_w_fp, w_vx_fp - step_fp);
      } else {
        gap_fp = max_int(min_g_fp, gap_fp - step_fp);
      }
    }
  }

  bool is_8bit = false;
  GBitmap *fb = capture_supported_fb(ctx, &is_8bit);
  GRect fb_bounds = fb ? gbitmap_get_bounds(fb) : GRectZero;
  GPoint draw_origin = fb ? layer_convert_point_to_screen(layer, center) : center;

  GColor8 src = g_settings.tick_color;
  bool bw_white = gcolor_equal(src, GColorWhite);

  if (!fb) {
    graphics_context_set_stroke_color(ctx, g_settings.tick_color);
    graphics_context_set_stroke_width(ctx, is_bold ? 2 : 1);
  }

  RomanSlotCtx rc = {
    .cx_fp = draw_origin.x * ROMAN_FP,
    .cy_fp = draw_origin.y * ROMAN_FP,
    .num_r_fp = num_r_fp,
    .half_h_fp = half_h_fp,
    .w_vx_fp = w_vx_fp,
    .serif_half_fp = serif_half_fp,
    .outer_r_fp = outer_r_fp,
    .is_spoke = is_spoke,
    .is_serif = is_serif,
  };

  for (int slot = 0; slot < 24; slot += slot_step) {
    int hour = hour_label_at_slot(slot);
    const char *text = k_roman[(hour == 0) ? 23 : (hour - 1)];

    int32_t total_w_fp = 0;
    for (const char *p = text; *p; p++) {
      total_w_fp += (*p == 'I') ? 0 : w_vx_fp;
      if (*(p + 1)) {
        total_w_fp += gap_fp;
      }
    }

    rc.slot_ang = (TRIG_MAX_ANGLE * slot) / 24;
    rc.slot_sin = sin_lookup(rc.slot_ang);
    rc.slot_cos = cos_lookup(rc.slot_ang);
    int32_t spoke_ang = rc.slot_ang - (TRIG_MAX_ANGLE / 4);
    rc.spoke_sin = sin_lookup(spoke_ang);
    rc.spoke_cos = cos_lookup(spoke_ang);

    int32_t u_fp = -total_w_fp / 2;
    for (const char *p = text; *p; p++) {
      RomanSeg segs[6];
      int seg_count = build_roman_glyph_segs(segs, &rc, *p, u_fp);
      u_fp += ((*p == 'I') ? 0 : w_vx_fp) + gap_fp;

      if (!fb) {
        for (int i = 0; i < seg_count; i++) {
          graphics_draw_line(ctx,
                             GPoint((int16_t)div_round(segs[i].x0, ROMAN_FP),
                                    (int16_t)div_round(segs[i].y0, ROMAN_FP)),
                             GPoint((int16_t)div_round(segs[i].x1, ROMAN_FP),
                                    (int16_t)div_round(segs[i].y1, ROMAN_FP)));
        }
        continue;
      }

      rasterize_roman_segs(fb, fb_bounds, segs, seg_count, outer_r_fp,
                           cov_thresh_sq, src, is_8bit, bw_white);
    }
  }

  if (fb) {
    graphics_release_frame_buffer(ctx, fb);
  }
}
