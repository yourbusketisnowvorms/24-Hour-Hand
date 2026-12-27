#pragma once

#include <pebble.h>

void load_sunset_cache(void);
void save_sunset_cache(void);
void load_badge_cache(void);
void save_badge_cache(void);

void default_settings(void);
void load_settings(void);
void save_settings(void);

void inbox_received_handler(DictionaryIterator *iter, void *context);
