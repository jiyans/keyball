/*
This is the c configuration file for the keymap

Copyright 2022 @Yowkees
Copyright 2022 MURAOKA Taro (aka KoRoN, @kaoriya)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#pragma once

#ifdef RGBLIGHT_ENABLE
#define RGBLIGHT_EFFECT_STATIC_GRADIENT
#endif

#define TAP_CODE_DELAY 5

// Keyball39 handedness detection is inverted on newer QMK builds.
#define SPLIT_HAND_MATRIX_GRID_LOW_IS_LEFT

#define POINTING_DEVICE_AUTO_MOUSE_ENABLE
#define AUTO_MOUSE_DEFAULT_LAYER 4

#define KEYBALL_CPI_DEFAULT 1000
#define KEYBALL_SCROLL_DIV_DEFAULT 5
// Frees flash for the BTN3_BTN8 tap/hold key.
#define KEYBALL_SCROLLBALL_INHIVITOR 0

#define POINTING_DEVICE_HIRES_SCROLL_ENABLE
#define POINTING_DEVICE_HIRES_SCROLL_MULTIPLIER 16
#define WHEEL_EXTENDED_REPORT

#define COMBO_TERM 35
#define COMBO_MUST_TAP_PER_COMBO
// All four combos use two keys; compact storage supports up to six.
#define EXTRA_SHORT_COMBOS

// The Fn dance uses the normal 200 ms tapping term; unused Fn expires safely.
#define ONESHOT_TIMEOUT 5000

// Only letter Shift mod-taps get the shorter deadline; nested layer chords resolve early.
#define JJS_SHIFT_TAPPING_TERM 150
#define TAPPING_TERM_PER_KEY
#define PERMISSIVE_HOLD_PER_KEY

// Only Space starts a fresh layer-hold decision after a recent tap.
#define QUICK_TAP_TERM_PER_KEY
