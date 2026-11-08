/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

// Include after quantum.h. QMK still owns tap/hold timing and release ordering.
static bool jjs_is_shift_mod_tap(uint16_t keycode) {
    // QMK's five-bit mod-tap encoding uses this bit for either Shift side.
    return IS_QK_MOD_TAP(keycode) && (QK_MOD_TAP_GET_MODS(keycode) & MOD_LSFT);
}

bool get_permissive_hold(uint16_t keycode, keyrecord_t *record) {
    return keycode == LT(2, KC_SPC) || jjs_is_shift_mod_tap(keycode);
}

uint16_t get_tapping_term(uint16_t keycode, keyrecord_t *record) {
    // Buffered keys can retain their base keycode until the layer tap resolves.
    // Numeric-layer mod-taps must use the original deadline even in that case.
    if (layer_state_is(2)) {
        return TAPPING_TERM;
    }
    return (keycode == LSFT_T(KC_S) || keycode == RSFT_T(KC_L)) ? JJS_SHIFT_TAPPING_TERM : TAPPING_TERM;
}

uint16_t get_quick_tap_term(uint16_t keycode, keyrecord_t *record) {
    return keycode == LT(2, KC_SPC) ? 0 : QUICK_TAP_TERM;
}
