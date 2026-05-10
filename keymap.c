/*
 * Drop ALT V1 - Custom Keymap for Riswan
 */

#include QMK_KEYBOARD_H

#include "lighting_effects.h"

// ─── Layer definitions ───────────────────────────────────────────────────────
enum layers {
    BASE = 0,
    FN,
};

enum custom_keycodes {
    MD_BOOT = SAFE_RANGE,
    FN_TOGG,
};

#define FN_TAP_TERM 200

// ─── Key layout ──────────────────────────────────────────────────────────────
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {

    [BASE] = LAYOUT_65_ansi_blocker(
        QK_GESC, KC_1,    KC_2,    KC_3,    KC_4,    KC_5,    KC_6,    KC_7,    KC_8,    KC_9,    KC_0,    KC_MINS, KC_EQL,  KC_BSLS, KC_DEL,
        KC_TAB,  KC_Q,    KC_W,    KC_E,    KC_R,    KC_T,    KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,    KC_LBRC, KC_RBRC, KC_BSPC, KC_HOME,
        KC_LCTL, KC_A,    KC_S,    KC_D,    KC_F,    KC_G,    KC_H,    KC_J,    KC_K,    KC_L,    KC_SCLN, KC_QUOT,          KC_ENT,  KC_END,
        KC_LSFT, KC_Z,    KC_X,    KC_C,    KC_V,    KC_B,    KC_N,    KC_M,    KC_COMM, KC_DOT,  KC_SLSH, KC_RSFT,          KC_UP,   KC_PSCR,
        KC_CAPS, KC_LALT, KC_LGUI,                            KC_SPC,                             KC_RALT, FN_TOGG, KC_LEFT, KC_DOWN, KC_RGHT
    ),

    [FN] = LAYOUT_65_ansi_blocker(
        _______, KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,   KC_F6,   KC_F7,   KC_F8,   KC_F9,   KC_F10,  KC_F11,  KC_F12,  _______, KC_INS,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, KC_END,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,          _______, KC_VOLU,
        _______, _______, _______, _______, _______, MD_BOOT, _______, _______, _______, _______, _______, _______,          _______, KC_VOLD,
        _______, _______, _______,                            _______,                            _______, FN_TOGG, KC_MRWD, KC_MPLY, KC_MFFD
    ),

};

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    static uint32_t boot_timer;
    static bool fn_locked = false;
    static uint32_t fn_press_time = 0;
    static bool fn_is_held = false;

    if (record->event.pressed) {
        lighting_handle_keypress(record->event.key.row, record->event.key.col);
    }

    switch (keycode) {
        case FN_TOGG:
            if (record->event.pressed) {
                fn_press_time = timer_read32();
                fn_is_held = true;
                layer_on(FN);
            } else {
                fn_is_held = false;
                if (timer_elapsed32(fn_press_time) < FN_TAP_TERM) {
                    fn_locked = !fn_locked;
                    if (!fn_locked) {
                        layer_off(FN);
                    }
                } else if (!fn_locked) {
                    layer_off(FN);
                }
            }

            lighting_set_fn_locked(fn_locked);
            lighting_set_fn_active(fn_is_held || fn_locked);
            return false;

        case MD_BOOT:
            if (record->event.pressed) {
                boot_timer = timer_read32();
            } else if (timer_elapsed32(boot_timer) >= 500) {
                reset_keyboard();
            }
            return false;

        default:
            return true;
    }
}

void keyboard_post_init_user(void) {
    lighting_post_init();
}

void suspend_wakeup_init_user(void) {
    lighting_wakeup_init();
}

bool rgb_matrix_indicators_user(void) {
    return lighting_rgb_matrix_indicators();
}