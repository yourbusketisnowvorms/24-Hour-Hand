#pragma once

#include <pebble.h>

void draw_roman_numerals(Layer *layer, GContext *ctx, GPoint center,
                         int32_t radius, bool cardinal_only);
