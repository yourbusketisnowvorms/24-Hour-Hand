#include "app_state.h"
#include "settings.h"
#include "solar.h"

static bool s_sunset_tz_checked = false;

bool is_leap_year(int year) {
  return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

static int get_utc_offset_min(void) {
  if (!clock_is_timezone_set()) {
    return 0;
  }
  time_t now = time(NULL);
  struct tm *local_p = localtime(&now);
  if (!local_p) {
    return 0;
  }
  struct tm local_tm = *local_p;
  struct tm *utc_p = gmtime(&now);
  if (!utc_p) {
    return 0;
  }
  struct tm utc_tm = *utc_p;
  int diff = (local_tm.tm_hour - utc_tm.tm_hour) * 60 + (local_tm.tm_min - utc_tm.tm_min);
  if (local_tm.tm_yday != utc_tm.tm_yday) {
    bool local_ahead = (local_tm.tm_year > utc_tm.tm_year) ||
                       (local_tm.tm_year == utc_tm.tm_year && local_tm.tm_yday > utc_tm.tm_yday);
    diff += local_ahead ? 1440 : -1440;
  }
  return diff;
}

static bool sunset_pass_utc_min_e4(int yday, int days_in_year, int32_t hour_utc_e4,
                                   int32_t sin_lat, int32_t cos_lat, int32_t lon_e4,
                                   int32_t *out_utc_min_e4) {
  static const int32_t k_cos_zen_e6 = -14539; // cos(90.833 deg) * 1e6

  int64_t num = (int64_t)(yday - 1) * 240000 + (int64_t)hour_utc_e4 - 120000;
  int32_t gamma = (int32_t)((num * TRIG_MAX_ANGLE) / ((int64_t)days_in_year * 240000));
  int32_t c1 = cos_lookup(gamma);
  int32_t s1 = sin_lookup(gamma);
  int32_t c2 = cos_lookup(2 * gamma);
  int32_t s2 = sin_lookup(2 * gamma);
  int32_t c3 = cos_lookup(3 * gamma);
  int32_t s3 = sin_lookup(3 * gamma);

  // eqtime in 1/10000 minutes (229.18 * coeffs * 10000)
  int32_t eq_e4 = 172 + (int32_t)(((int64_t)4281 * c1 - (int64_t)73514 * s1
                                  - (int64_t)33495 * c2 - (int64_t)93618 * s2) / TRIG_MAX_RATIO);

  // decl in 1e-6 radians
  int32_t decl_e6 = 6918 + (int32_t)(((int64_t)-399912 * c1 + (int64_t)70257 * s1
                                     - (int64_t)6758 * c2 + (int64_t)907 * s2
                                     - (int64_t)2697 * c3 + (int64_t)1480 * s3) / TRIG_MAX_RATIO);
  int32_t decl_ang = (int32_t)(((int64_t)decl_e6 * 10430) / 1000000);
  int32_t cos_decl = cos_lookup(decl_ang);
  int32_t sin_decl = sin_lookup(decl_ang);

  int64_t denom = (int64_t)cos_lat * cos_decl;
  if (denom > -100 && denom < 100) {
    return false;
  }
  int64_t cos_ha_num = ((int64_t)k_cos_zen_e6 * TRIG_MAX_RATIO * TRIG_MAX_RATIO) / 1000000
                       - (int64_t)sin_lat * sin_decl;
  int64_t cos_ha_65k = (cos_ha_num * TRIG_MAX_RATIO) / denom;
  if (cos_ha_65k < -TRIG_MAX_RATIO || cos_ha_65k > TRIG_MAX_RATIO) {
    return false;
  }

  // Binary search acos(cos_ha_65k) over [0, pi]
  int32_t lo = 0;
  int32_t hi = TRIG_MAX_ANGLE / 2;
  while (lo < hi) {
    int32_t mid = (lo + hi) >> 1;
    if (cos_lookup(mid) > cos_ha_65k) {
      lo = mid + 1;
    } else {
      hi = mid;
    }
  }
  int32_t ha_deg_e4 = (int32_t)(((int64_t)lo * 3600000) / TRIG_MAX_ANGLE);
  *out_utc_min_e4 = 7200000 - 4 * (lon_e4 - ha_deg_e4) - eq_e4;
  return true;
}

static int compute_sunset_local_min(const struct tm *tm_local, int32_t lat_e4,
                                    int32_t lon_e4, int utc_offset_min) {
  int full_year = tm_local->tm_year + 1900;
  int days_in_year = is_leap_year(full_year) ? 366 : 365;
  int yday = tm_local->tm_yday + 1;
  int32_t lat_ang = (int32_t)(((int64_t)lat_e4 * TRIG_MAX_ANGLE) / 3600000);
  int32_t sin_lat = sin_lookup(lat_ang);
  int32_t cos_lat = cos_lookup(lat_ang);

  int32_t first_utc_e4 = 0;
  int32_t init_hour_e4 = 180000 - (utc_offset_min * 10000) / 60;
  if (!sunset_pass_utc_min_e4(yday, days_in_year, init_hour_e4,
                              sin_lat, cos_lat, lon_e4, &first_utc_e4)) {
    return -1;
  }
  int32_t second_utc_e4 = first_utc_e4;
  if (!sunset_pass_utc_min_e4(yday, days_in_year, first_utc_e4 / 60,
                              sin_lat, cos_lat, lon_e4, &second_utc_e4)) {
    second_utc_e4 = first_utc_e4;
  }

  int32_t local_min = (second_utc_e4 + utc_offset_min * 10000 + 5000) / 10000;
  return ((local_min % 1440) + 1440) % 1440;
}

void ensure_sunset_current(void) {
  if (!g_settings.has_location) {
    g_sunset_cache.sunset_min = DEFAULT_SUNSET_MIN;
    return;
  }
  bool same_day_loc = (g_current_time.tm_year == g_sunset_cache.year &&
                       g_current_time.tm_yday == g_sunset_cache.yday &&
                       g_settings.lat_e4 == g_sunset_cache.lat_e4 &&
                       g_settings.lon_e4 == g_sunset_cache.lon_e4 &&
                       g_sunset_cache.offset_min != 9999);
  if (same_day_loc && s_sunset_tz_checked && g_current_time.tm_min != 0) {
    return;
  }
  int offset_min = get_utc_offset_min();
  s_sunset_tz_checked = true;
  if (same_day_loc && offset_min == g_sunset_cache.offset_min) {
    return;
  }
  int computed = compute_sunset_local_min(&g_current_time,
                                          g_settings.lat_e4,
                                          g_settings.lon_e4,
                                          offset_min);
  g_sunset_cache.sunset_min = (int16_t)((computed >= 0) ? computed : DEFAULT_SUNSET_MIN);
  g_sunset_cache.year = (int16_t)g_current_time.tm_year;
  g_sunset_cache.yday = (int16_t)g_current_time.tm_yday;
  g_sunset_cache.offset_min = (int16_t)offset_min;
  g_sunset_cache.lat_e4 = g_settings.lat_e4;
  g_sunset_cache.lon_e4 = g_settings.lon_e4;
  save_sunset_cache();
}
