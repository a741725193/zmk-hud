/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <zmk_hud/hud.h>

#include <zephyr/sys/util.h>

static void hud_obj_reset(lv_obj_t *obj) {
    lv_obj_set_style_radius(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_outline_width(obj, 0, 0);
    lv_obj_set_style_shadow_width(obj, 0, 0);
    lv_obj_set_style_min_width(obj, 0, 0);
    lv_obj_set_style_min_height(obj, 0, 0);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
}

struct hud_battery hud_battery_create(lv_obj_t *parent, int x, int y, int w, int h) {
    struct hud_battery b = {0};

    b.outer = lv_obj_create(parent);
    lv_obj_set_pos(b.outer, x, y);
    lv_obj_set_size(b.outer, w, h);
    hud_obj_reset(b.outer);
    lv_obj_set_style_bg_color(b.outer, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(b.outer, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(b.outer, 1, 0);
    lv_obj_set_style_border_color(b.outer, lv_color_black(), 0);

    b.fill = lv_obj_create(parent);
    lv_obj_set_pos(b.fill, x + 2, y + 2);
    lv_obj_set_size(b.fill, 0, h - 4);
    hud_obj_reset(b.fill);
    lv_obj_set_style_bg_color(b.fill, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(b.fill, LV_OPA_COVER, 0);

    lv_obj_t *nub = lv_obj_create(parent);
    lv_obj_set_pos(nub, x + w, y + h / 2 - 2);
    lv_obj_set_size(nub, 2, 4);
    hud_obj_reset(nub);
    lv_obj_set_style_bg_color(nub, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(nub, LV_OPA_COVER, 0);

    return b;
}

void hud_battery_set(struct hud_battery *b, uint8_t level) {
    int max = lv_obj_get_width(b->outer) - 4;
    int fill;

    if (level > 100) {
        level = 100;
    }
    fill = (max * level) / 100;

    if (fill < 0) {
        fill = 0;
    }

    lv_obj_set_width(b->fill, fill);
    if (fill == 0) {
        lv_obj_add_flag(b->fill, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_remove_flag(b->fill, LV_OBJ_FLAG_HIDDEN);
    }
}

void hud_divider(lv_obj_t *parent, int y) {
    lv_obj_t *line = lv_obj_create(parent);
    lv_obj_set_pos(line, 0, y);
    lv_obj_set_size(line, 160, 1);
    hud_obj_reset(line);
    lv_obj_set_style_bg_color(line, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
}

lv_obj_t *hud_text(lv_obj_t *parent, const char *text, const lv_font_t *font,
                   lv_color_t color) {
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, color, 0);
    lv_obj_set_style_text_letter_space(label, 0, 0);
    return label;
}

void hud_text_set_fit(lv_obj_t *label, const char *text, int32_t max_w,
                      const lv_font_t *const *fonts, int count) {
    lv_point_t size;
    const lv_font_t *chosen = fonts[count - 1];

    for (int i = 0; i < count; i++) {
        lv_text_get_size(&size, text, fonts[i], 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
        if (size.x <= max_w) {
            chosen = fonts[i];
            break;
        }
    }

    lv_obj_set_style_text_font(label, chosen, 0);
    lv_label_set_text(label, text);
}

void hud_chip_set(lv_obj_t *chip, lv_obj_t *label, lv_obj_t *shadow_label, bool active) {
    lv_obj_set_style_bg_color(chip, active ? lv_color_black() : lv_color_white(), 0);
    lv_obj_set_style_bg_opa(chip, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(label, active ? lv_color_white() : lv_color_black(), 0);

    if (shadow_label) {
        if (active) {
            lv_obj_remove_flag(shadow_label, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(shadow_label, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

static lv_point_t gem_outer[] = {{80, 28}, {56, 42}, {64, 60}, {80, 66},
                                 {96, 60}, {104, 42}, {80, 28}};
static lv_point_t gem_girdle[] = {{56, 42}, {104, 42}};
static lv_point_t gem_crown[] = {{80, 28}, {80, 42}};
static lv_point_t gem_table[] = {{68, 35}, {92, 35}};
static lv_point_t gem_left[] = {{80, 42}, {64, 60}};
static lv_point_t gem_right[] = {{80, 42}, {96, 60}};
static lv_point_t gem_bottom[] = {{80, 42}, {80, 66}};

static lv_obj_t *gem_line(lv_obj_t *parent, lv_point_t *points, uint32_t count) {
    lv_obj_t *line = lv_line_create(parent);
    lv_obj_set_pos(line, 0, 0);
    lv_obj_set_size(line, 160, 68);
    lv_obj_remove_flag(line, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(line, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_opa(line, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(line, 0, 0);
    lv_obj_set_style_pad_all(line, 0, 0);
    lv_obj_set_style_line_width(line, 1, 0);
    lv_obj_set_style_line_color(line, lv_color_black(), 0);
    lv_line_set_points(line, points, count);
    return line;
}

void hud_draw_gem(lv_obj_t *parent) {
    gem_line(parent, gem_outer, 7);
    gem_line(parent, gem_girdle, 2);
    gem_line(parent, gem_crown, 2);
    gem_line(parent, gem_table, 2);
    gem_line(parent, gem_left, 2);
    gem_line(parent, gem_right, 2);
    gem_line(parent, gem_bottom, 2);

    static const int sparkles[][2] = {{30, 34}, {128, 44}, {24, 54}, {136, 58}};
    for (size_t i = 0; i < ARRAY_SIZE(sparkles); i++) {
        lv_obj_t *spark = hud_text(parent, "+", &lv_font_montserrat_12,
                                   lv_color_black());
        lv_obj_set_pos(spark, sparkles[i][0] - 3, sparkles[i][1] - 5);
    }
}
