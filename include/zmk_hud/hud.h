/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <lvgl.h>

struct hud_battery {
    lv_obj_t *outer;
    lv_obj_t *fill;
};

struct hud_battery hud_battery_create(lv_obj_t *parent, int x, int y, int w, int h);
void hud_battery_set(struct hud_battery *b, uint8_t level);

void hud_divider(lv_obj_t *parent, int y);
lv_obj_t *hud_text(lv_obj_t *parent, const char *text, const lv_font_t *font,
                   lv_color_t color);
void hud_text_set_fit(lv_obj_t *label, const char *text, int32_t max_w,
                      const lv_font_t *const *fonts, int count);

void hud_chip_set(lv_obj_t *chip, lv_obj_t *label, lv_obj_t *shadow_label, bool active);
void hud_draw_gem(lv_obj_t *parent);
