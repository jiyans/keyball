/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

// Include after quantum.h. QMK owns tap counting, interruption and timeouts.
enum {
    TD_LANG1_FN,
};

enum {
    LANG1_HOLD_LAYER = 1,
    LANG1_FN_LAYER   = 5,
};

bool caps_word_press_user(uint16_t keycode) {
    switch (keycode) {
        case KC_A ... KC_Z:
        case KC_MINS:
            add_weak_mods(MOD_BIT(KC_LSFT));
            return true;

        case KC_1 ... KC_0:
        case KC_BSPC:
        case KC_DEL:
        case KC_UNDS:
        case TD(TD_LANG1_FN): // Let LANG1 resolve as a layer hold or toggle chord.
            return true;

        default:
            return false;
    }
}

static uint16_t lang1_fn_press_timer;
static bool     lang1_fn_hold_active;
static bool     lang1_fn_arm_on_release;

static uint16_t lang1_fn_tapping_term(void) {
    return GET_TAPPING_TERM(TD(TD_LANG1_FN), &(keyrecord_t){0});
}

static void lang1_fn_each_tap(tap_dance_state_t *state, void *user_data) {
    lang1_fn_press_timer = timer_read();
}

static void lang1_fn_each_release(tap_dance_state_t *state, void *user_data) {
    if (state->count == 2 && !state->finished && timer_elapsed(lang1_fn_press_timer) <= lang1_fn_tapping_term()) {
        // Finish now, but arm only from reset, after this release is processed.
        // Arming on the second press lets the dance itself consume its layer.
        lang1_fn_arm_on_release = true;
        state->finished        = true;
    }
}

static void lang1_fn_finished(tap_dance_state_t *state, void *user_data) {
    uint8_t taps = state->count;
    if (state->pressed) {
        // Timeout or interruption while down is a hold; resolve the layer
        // before QMK processes the interrupting key, without a timing pause.
        --taps;
        lang1_fn_hold_active = true;
        layer_on(LANG1_HOLD_LAYER);
    }
    if (taps) {
        caps_word_off(); // A resolved language tap ends the word; a layer hold does not.
    }
    while (taps--) {
        tap_code(KC_LNG1);
    }
}

static void lang1_fn_reset(tap_dance_state_t *state, void *user_data) {
    if (lang1_fn_hold_active) {
        layer_off(LANG1_HOLD_LAYER);
        lang1_fn_hold_active = false;
    }
    if (lang1_fn_arm_on_release) {
        lang1_fn_arm_on_release = false;
        // Native one-shot handling preserves real modifiers and held mod-taps,
        // consumes the next non-modifier, and supplies its matching key release.
        // Unlike an OSL key held down, this dance has no later release to
        // undo native set_oneshot_layer's layer_on fallback when disabled.
        if (is_oneshot_enabled()) {
            set_oneshot_layer(LANG1_FN_LAYER, ONESHOT_OTHER_KEY_PRESSED);
        } else {
            caps_word_off();
            tap_code(KC_LNG1);
            tap_code(KC_LNG1);
        }
    }
}

tap_dance_action_t tap_dance_actions[] = {
    [TD_LANG1_FN] = ACTION_TAP_DANCE_FN_ADVANCED_WITH_RELEASE(lang1_fn_each_tap, lang1_fn_each_release, lang1_fn_finished, lang1_fn_reset),
};
