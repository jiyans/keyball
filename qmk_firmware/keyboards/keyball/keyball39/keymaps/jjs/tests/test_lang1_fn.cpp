// SPDX-License-Identifier: GPL-2.0-or-later
// Native QMK integration tests: real matrix scanning, tap dance, mod-tap,
// one-shot timeout, action caching, and keyboard reports. The production dance
// is included by native_keymap.c, never reimplemented in this test.
#include <algorithm>
#include <array>
#include <vector>
#include "test_common.hpp"
#include "action_util.h"

using testing::_;
using testing::AnyNumber;

namespace {
constexpr uint8_t fn_layer = 5;
constexpr uint8_t hold_layer = 1;
enum Position { Thumb, C, V, B, S, D, F, W, E, R, T, X, G, A, Ctrl, Alt, Shift, Gui, Plain, RightGui, RightAlt, RightShift, RightCtrl, I, Space, PositionCount };
struct Binding { uint16_t base; uint16_t fn; };
// Isolated test matrix, not a duplicate of the production dance/state machine.
// These bindings assert the requested Fn/mod-tap contract on native QMK.
const std::array<Binding, PositionCount> bindings = {{
    {TD(0), TD(0)},
    {KC_C, KC_F1}, {KC_V, KC_F2}, {KC_B, KC_F3},
    {LSFT_T(KC_S), LSFT_T(KC_F4)}, {LALT_T(KC_D), LALT_T(KC_F5)}, {LGUI_T(KC_F), LGUI_T(KC_F6)},
    {KC_W, KC_F7}, {KC_E, KC_F8}, {KC_R, KC_F9}, {KC_T, KC_F10},
    {KC_X, KC_F11}, {KC_G, KC_F12}, {LCTL_T(KC_A), LCTL_T(KC_A)},
    {KC_LCTL, KC_LCTL}, {KC_LALT, KC_LALT}, {KC_LSFT, KC_LSFT}, {KC_LGUI, KC_LGUI},
    {KC_Y, KC_Y}, {RGUI_T(KC_J), RGUI_T(KC_J)}, {RALT_T(KC_K), RALT_T(KC_K)},
    {RSFT_T(KC_L), RSFT_T(KC_L)}, {RCTL_T(KC_SCLN), RCTL_T(KC_SCLN)},
    {KC_I, KC_I}, {LT(2, KC_SPC), LT(2, KC_SPC)},
}};

bool contains(const report_keyboard_t &report, uint8_t code) {
    return std::find(std::begin(report.keys), std::end(report.keys), code) != std::end(report.keys);
}
}

class Lang1Fn : public TestFixture {
protected:
    TestDriver driver;
    std::vector<report_keyboard_t> reports;
    std::vector<KeymapKey> physical_keys;

    void SetUp() override {
        EXPECT_CALL(driver, send_keyboard_mock(_)).Times(AnyNumber()).WillRepeatedly([this](report_keyboard_t &report) { reports.push_back(report); });
        physical_keys.reserve(bindings.size());
        for (unsigned pos = 0; pos < bindings.size(); ++pos) {
            physical_keys.emplace_back(0, pos % MATRIX_COLS, pos / MATRIX_COLS, bindings[pos].base);
        }
        for (uint8_t layer = 0; layer <= fn_layer; ++layer) {
            for (unsigned pos = 0; pos < bindings.size(); ++pos) {
                uint16_t code = layer == 0 ? bindings[pos].base : KC_TRNS;
                if (layer == fn_layer) code = bindings[pos].fn;
                if (layer == hold_layer && pos == X) code = S(KC_LBRC);
                if (layer == hold_layer && pos == B) code = S(KC_RBRC);
                if (layer == 2 && pos == W) code = KC_7;
                if (layer == 2 && pos == S) code = LSFT_T(KC_4);
                if (layer == 2 && pos == Space) code = KC_BSPC;
                // Layer4 activation stands in for mouse motion; no sensor mock.
                if (layer == 4 && pos == C) code = KC_BTN1;
                add_key(KeymapKey(layer, pos % MATRIX_COLS, pos / MATRIX_COLS, code));
            }
        }
    }


    KeymapKey &key(Position pos) { return physical_keys[pos]; }
    void press(Position pos) { key(pos).press(); run_one_scan_loop(); }
    void release(Position pos) { key(pos).release(); run_one_scan_loop(); }
    void tap(Position pos) { tap_key(key(pos)); }
    void arm() {
        tap(Thumb);
        idle_for(10);
        tap(Thumb);
        run_one_scan_loop();
        ASSERT_TRUE(layer_state_is(fn_layer));
        ASSERT_TRUE(is_oneshot_layer_active());
        ASSERT_EQ(get_oneshot_layer(), fn_layer);
        EXPECT_EQ(count(KC_LNG1), 0u);
    }
    size_t count(uint8_t code) const {
        return std::count_if(reports.begin(), reports.end(), [=](const report_keyboard_t &report) { return contains(report, code); });
    }
    bool chord(uint8_t code, uint8_t mods) const {
        return std::any_of(reports.begin(), reports.end(), [=](const report_keyboard_t &report) { return contains(report, code) && report.mods == mods; });
    }
    void clean() {
        EXPECT_FALSE(layer_state_is(fn_layer));
        EXPECT_FALSE(is_oneshot_layer_active());
        EXPECT_EQ(get_mods(), 0);
        EXPECT_EQ(get_weak_mods(), 0);
        for (uint8_t code : keyboard_report->keys) EXPECT_EQ(code, 0);
    }
};

class FastShift : public Lang1Fn, public testing::WithParamInterface<std::pair<Position, uint8_t>> {};
TEST_P(FastShift, CompletedInnerTapUsesShiftBeforeTimeout) {
    press(GetParam().first);
    idle_for(40);
    press(I);
    idle_for(10);
    release(I);
    EXPECT_TRUE(chord(KC_I, MOD_BIT(GetParam().second)));
    EXPECT_EQ(count(GetParam().first == S ? KC_S : KC_L), 0u);
    release(GetParam().first);
    clean();
}

TEST_P(FastShift, QuickRollingLettersDoNotBecomeShiftChords) {
    press(GetParam().first);
    idle_for(40);
    press(I);
    EXPECT_EQ(get_mods(), 0);
    idle_for(10);
    release(GetParam().first);
    idle_for(10);
    release(I);
    EXPECT_TRUE(chord(GetParam().first == S ? KC_S : KC_L, 0));
    EXPECT_TRUE(chord(KC_I, 0));
    EXPECT_TRUE(std::all_of(reports.begin(), reports.end(), [](const report_keyboard_t &r) { return r.mods == 0; }));
    clean();
}

TEST_P(FastShift, HoldAbove150ButBelow200ActivatesShift) {
    press(GetParam().first);
    idle_for(160);
    press(I);
    EXPECT_TRUE(chord(KC_I, MOD_BIT(GetParam().second)));
    release(I);
    release(GetParam().first);
    EXPECT_EQ(count(GetParam().first == S ? KC_S : KC_L), 0u);
    clean();
}

TEST_P(FastShift, UninterruptedPressBelow150RemainsALetter) {
    press(GetParam().first);
    idle_for(140);
    release(GetParam().first);
    EXPECT_TRUE(chord(GetParam().first == S ? KC_S : KC_L, 0));
    EXPECT_TRUE(std::all_of(reports.begin(), reports.end(), [](const report_keyboard_t &r) { return r.mods == 0; }));
    clean();
}

TEST_P(FastShift, ShiftReleaseBeforeLetterClearsModifierWithoutLeakingBaseKey) {
    press(GetParam().first);
    idle_for(160);
    press(I);
    release(GetParam().first);
    EXPECT_EQ(get_mods(), 0);
    release(I);
    EXPECT_TRUE(chord(KC_I, MOD_BIT(GetParam().second)));
    EXPECT_EQ(count(GetParam().first == S ? KC_S : KC_L), 0u);
    clean();
}

INSTANTIATE_TEST_CASE_P(BothShiftSides, FastShift, testing::Values(
    std::make_pair(S, uint8_t(KC_LSFT)), std::make_pair(RightShift, uint8_t(KC_RSFT))));

TEST_F(Lang1Fn, FastFnShiftChordKeepsModifierAndConsumesFunctionOnce) {
    arm();
    press(S);
    idle_for(40);
    press(B);
    idle_for(10);
    release(B);
    EXPECT_TRUE(chord(KC_F3, MOD_BIT(KC_LSFT)));
    EXPECT_EQ(count(KC_F4), 0u);
    release(S);
    clean();
}

TEST_F(Lang1Fn, NonShiftModTapKeepsItsExistingNestedTapPolicy) {
    press(A);
    idle_for(40);
    tap(I);
    release(A);
    EXPECT_TRUE(chord(KC_A, 0));
    EXPECT_TRUE(chord(KC_I, 0));
    EXPECT_TRUE(std::all_of(reports.begin(), reports.end(), [](const report_keyboard_t &r) { return r.mods == 0; }));
    clean();
}

TEST_F(Lang1Fn, SpaceAfterSeparatorCanHoldLayerWithoutAnotherSpace) {
    tap(Space);
    idle_for(40);
    press(Space);
    idle_for(TAPPING_TERM + 10);
    EXPECT_TRUE(layer_state_is(2));
    tap(W);
    EXPECT_TRUE(chord(KC_7, 0));
    EXPECT_EQ(count(KC_W), 0u);
    release(Space);
    EXPECT_FALSE(layer_state_is(2));
    EXPECT_EQ(count(KC_SPC), 1u);
    clean();
}

TEST_F(Lang1Fn, TwoDeliberateSpaceTapsRemainTwoSpaces) {
    tap(Space);
    idle_for(40);
    tap(Space);
    EXPECT_EQ(count(KC_SPC), 2u);
    EXPECT_FALSE(layer_state_is(2));
    clean();
}

TEST_F(Lang1Fn, OtherModTapRetainsTapThenHoldRepeat) {
    tap(A);
    idle_for(40);
    press(A);
    idle_for(TAPPING_TERM + 10);
    EXPECT_EQ(get_mods(), 0);
    release(A);
    EXPECT_EQ(count(KC_A), 2u);
    clean();
}

class SpaceToFour : public Lang1Fn, public testing::WithParamInterface<std::pair<uint16_t, uint16_t>> {};
TEST_P(SpaceToFour, SeparatorThenRapidLayerChordEmitsOneSpaceAndFour) {
    tap(Space);
    idle_for(GetParam().first);
    press(Space);
    idle_for(20);
    press(S);
    idle_for(GetParam().second);
    release(S);
    EXPECT_TRUE(layer_state_is(2));
    EXPECT_TRUE(chord(KC_4, 0));
    EXPECT_EQ(count(KC_SPC), 1u);
    EXPECT_EQ(count(KC_S), 0u);
    EXPECT_EQ(count(KC_BSPC), 0u);
    release(Space);
    EXPECT_FALSE(layer_state_is(2));
    clean();
}
INSTANTIATE_TEST_CASE_P(RapidAndSeparatedTaps, SpaceToFour, testing::Values(
    std::make_pair(uint16_t(0), uint16_t(20)),
    std::make_pair(uint16_t(220), uint16_t(20)),
    std::make_pair(uint16_t(0), uint16_t(160)),
    std::make_pair(uint16_t(220), uint16_t(160))));

TEST_F(Lang1Fn, TypingAfterSpaceReleaseDoesNotActivateNumericLayer) {
    press(Space);
    idle_for(20);
    press(S);
    idle_for(10);
    release(Space);
    idle_for(10);
    release(S);
    EXPECT_TRUE(chord(KC_SPC, 0));
    EXPECT_TRUE(chord(KC_S, 0));
    EXPECT_EQ(count(KC_4), 0u);
    EXPECT_FALSE(layer_state_is(2));
    clean();
}


TEST_F(Lang1Fn, ControlRetainsItsLongerHoldDeadline) {
    press(A);
    idle_for(160);
    press(I);
    release(A);
    release(I);
    EXPECT_TRUE(chord(KC_A, 0));
    EXPECT_TRUE(chord(KC_I, 0));
    EXPECT_TRUE(std::all_of(reports.begin(), reports.end(), [](const report_keyboard_t &r) { return r.mods == 0; }));
    clean();
}

TEST_F(Lang1Fn, SpaceRetainsItsLongerHoldDeadline) {
    press(Space);
    idle_for(160);
    EXPECT_FALSE(layer_state_is(2));
    release(Space);
    EXPECT_TRUE(chord(KC_SPC, 0));
    clean();
}

TEST_F(Lang1Fn, Lang1DoubleTapWindowRemainsLongerThanShiftDeadline) {
    tap(Thumb);
    idle_for(170);
    tap(Thumb);
    EXPECT_TRUE(is_oneshot_layer_active());
    EXPECT_EQ(count(KC_LNG1), 0u);
    tap(C);
    EXPECT_TRUE(chord(KC_F1, 0));
    clean();
}

TEST_F(Lang1Fn, SingleTapSendsExactlyOneLang1AfterDecision) {
    tap(Thumb);
    EXPECT_EQ(count(KC_LNG1), 0u);
    idle_for(TAPPING_TERM + 10);
    EXPECT_EQ(count(KC_LNG1), 1u);
    EXPECT_FALSE(layer_state_is(hold_layer));
    clean();
}

TEST_F(Lang1Fn, DoubleTapArmsOnlyAfterSecondReleaseWithoutLang1) {
    tap(Thumb);
    idle_for(10);
    press(Thumb);
    EXPECT_FALSE(layer_state_is(fn_layer));
    release(Thumb);
    EXPECT_TRUE(layer_state_is(fn_layer));
    EXPECT_TRUE(is_oneshot_layer_active());
    EXPECT_EQ(count(KC_LNG1), 0u);
    tap(C);
    EXPECT_EQ(count(KC_F1), 1u);
    clean();
}

TEST_F(Lang1Fn, HoldKeepsExistingLayerOneUntilRelease) {
    press(Thumb);
    idle_for(TAPPING_TERM + 10);
    EXPECT_TRUE(layer_state_is(hold_layer));
    EXPECT_FALSE(layer_state_is(fn_layer));
    release(Thumb);
    EXPECT_FALSE(layer_state_is(hold_layer));
    EXPECT_EQ(count(KC_LNG1), 0u);
    clean();
}

TEST_F(Lang1Fn, DoubleTapThenHoldUsesLayerOneNotOneShot) {
    tap(Thumb);
    idle_for(10);
    press(Thumb);
    idle_for(TAPPING_TERM + 10);
    EXPECT_TRUE(layer_state_is(hold_layer));
    EXPECT_FALSE(layer_state_is(fn_layer));
    release(Thumb);
    EXPECT_FALSE(layer_state_is(hold_layer));
    EXPECT_EQ(count(KC_LNG1), 1u); // First tap remains LANG1 before the hold.
    clean();
}

TEST_F(Lang1Fn, InterruptedReleasedTapSendsLang1BeforeOrdinaryKey) {
    tap(Thumb);
    tap(Plain);
    ASSERT_GE(reports.size(), 4u);
    EXPECT_TRUE(contains(reports.front(), KC_LNG1));
    EXPECT_EQ(count(KC_LNG1), 1u);
    EXPECT_EQ(count(KC_Y), 1u);
    clean();
}

class FastSymbols : public Lang1Fn, public testing::WithParamInterface<std::pair<Position, uint8_t>> {};
TEST_P(FastSymbols, InterruptedHoldActivatesSymbolsBeforeTheTappingTerm) {
    press(Thumb);
    idle_for(40);
    press(GetParam().first);
    EXPECT_TRUE(layer_state_is(hold_layer));
    EXPECT_TRUE(chord(GetParam().second, MOD_BIT(KC_LSFT)));
    EXPECT_EQ(count(KC_LNG1), 0u);
    release(GetParam().first);
    EXPECT_TRUE(layer_state_is(hold_layer));
    release(Thumb);
    EXPECT_FALSE(layer_state_is(hold_layer));
    clean();
}

TEST_P(FastSymbols, ReleasingThumbBeforeSymbolDoesNotLeakBaseKeyOrShift) {
    press(Thumb);
    idle_for(40);
    press(GetParam().first);
    EXPECT_TRUE(chord(GetParam().second, MOD_BIT(KC_LSFT)));
    release(Thumb);
    EXPECT_FALSE(layer_state_is(hold_layer));
    release(GetParam().first);
    EXPECT_EQ(count(GetParam().first == X ? KC_X : KC_B), 0u);
    EXPECT_EQ(count(KC_LNG1), 0u);
    clean();
}

INSTANTIATE_TEST_CASE_P(Braces, FastSymbols, testing::Values(
    std::make_pair(X, uint8_t(KC_LBRC)), std::make_pair(B, uint8_t(KC_RBRC))));

TEST_F(Lang1Fn, TapThenInterruptedHoldSendsOneLang1AndUsesSymbolsNotFn) {
    tap(Thumb);
    idle_for(10);
    press(Thumb);
    idle_for(40);
    press(B);
    EXPECT_TRUE(layer_state_is(hold_layer));
    EXPECT_FALSE(layer_state_is(fn_layer));
    EXPECT_TRUE(chord(KC_RBRC, MOD_BIT(KC_LSFT)));
    EXPECT_EQ(count(KC_LNG1), 1u);
    release(B);
    release(Thumb);
    EXPECT_FALSE(layer_state_is(hold_layer));
    clean();
}


TEST_F(Lang1Fn, SeparatedTapsRemainTwoLang1Taps) {
    tap(Thumb);
    idle_for(TAPPING_TERM + 10);
    tap(Thumb);
    idle_for(TAPPING_TERM + 10);
    EXPECT_EQ(count(KC_LNG1), 2u);
    clean();
}

class FunctionKeys : public Lang1Fn, public testing::WithParamInterface<std::pair<Position, uint8_t>> {};
TEST_P(FunctionKeys, TapEmitsRequestedFunctionOnceAndNextKeyIsBase) {
    arm();
    tap(GetParam().first);
    idle_for(TAPPING_TERM + 10);
    EXPECT_EQ(count(GetParam().second), 1u);
    clean();
    tap(Plain);
    EXPECT_EQ(count(KC_Y), 1u);
    clean();
}
INSTANTIATE_TEST_CASE_P(AllTwelve, FunctionKeys, testing::Values(
    std::make_pair(C, uint8_t(KC_F1)), std::make_pair(V, uint8_t(KC_F2)), std::make_pair(B, uint8_t(KC_F3)),
    std::make_pair(S, uint8_t(KC_F4)), std::make_pair(D, uint8_t(KC_F5)), std::make_pair(F, uint8_t(KC_F6)),
    std::make_pair(W, uint8_t(KC_F7)), std::make_pair(E, uint8_t(KC_F8)), std::make_pair(R, uint8_t(KC_F9)),
    std::make_pair(T, uint8_t(KC_F10)), std::make_pair(X, uint8_t(KC_F11)), std::make_pair(G, uint8_t(KC_F12))));

TEST_F(Lang1Fn, BasicModifiersSurviveWithoutConsumingFn) {
    arm();
    for (Position pos : {Ctrl, Alt, Shift, Gui}) {
        press(pos);
        EXPECT_TRUE(is_oneshot_layer_active());
        EXPECT_TRUE(layer_state_is(fn_layer));
    }
    tap(B);
    EXPECT_TRUE(chord(KC_F3, MOD_BIT(KC_LCTL) | MOD_BIT(KC_LALT) | MOD_BIT(KC_LSFT) | MOD_BIT(KC_LGUI)));
    for (Position pos : {Gui, Shift, Alt, Ctrl}) release(pos);
    clean();
}

TEST_F(Lang1Fn, CtrlAltF3AndReturnF2WorkWithModifiersPressedBeforeDance) {
    press(Ctrl);
    press(Alt);
    arm();
    tap(B);
    EXPECT_TRUE(chord(KC_F3, MOD_BIT(KC_LCTL) | MOD_BIT(KC_LALT)));
    release(Alt);
    release(Ctrl);
    clean();
    arm();
    press(Ctrl);
    press(Alt);
    tap(V);
    EXPECT_TRUE(chord(KC_F2, MOD_BIT(KC_LCTL) | MOD_BIT(KC_LALT)));
    release(Alt);
    release(Ctrl);
    clean();
}

TEST_F(Lang1Fn, CtrlShiftF5WorksWithHomeRowModifiersAfterDance) {
    arm();
    press(A);
    idle_for(TAPPING_TERM + 10);
    EXPECT_TRUE(is_oneshot_layer_active());
    press(S);
    idle_for(TAPPING_TERM + 10);
    EXPECT_TRUE(is_oneshot_layer_active());
    EXPECT_EQ(get_mods(), MOD_BIT(KC_LCTL) | MOD_BIT(KC_LSFT));
    tap(D);
    EXPECT_TRUE(chord(KC_F5, MOD_BIT(KC_LCTL) | MOD_BIT(KC_LSFT)));
    release(S);
    release(A);
    clean();
}

TEST_F(Lang1Fn, CtrlAltF3WorksWithHomeRowModifiersAfterDance) {
    arm();
    press(A);
    idle_for(TAPPING_TERM + 10);
    press(D);
    idle_for(TAPPING_TERM + 10);
    EXPECT_TRUE(is_oneshot_layer_active());
    tap(B);
    EXPECT_TRUE(chord(KC_F3, MOD_BIT(KC_LCTL) | MOD_BIT(KC_LALT)));
    release(D);
    release(A);
    clean();
}

class HeldModifiers : public Lang1Fn, public testing::WithParamInterface<std::pair<Position, uint8_t>> {};
TEST_P(HeldModifiers, HoldDoesNotConsumeFnAndReleaseAfterConsumptionClearsModifier) {
    arm();
    press(GetParam().first);
    idle_for(TAPPING_TERM + 10);
    EXPECT_TRUE(is_oneshot_layer_active());
    EXPECT_EQ(get_mods(), MOD_BIT(GetParam().second));
    tap(B);
    EXPECT_TRUE(chord(KC_F3, MOD_BIT(GetParam().second)));
    release(GetParam().first);
    clean();
}
INSTANTIATE_TEST_CASE_P(EveryHomeRowRole, HeldModifiers, testing::Values(
    std::make_pair(A, uint8_t(KC_LCTL)), std::make_pair(S, uint8_t(KC_LSFT)),
    std::make_pair(D, uint8_t(KC_LALT)), std::make_pair(F, uint8_t(KC_LGUI)),
    std::make_pair(RightGui, uint8_t(KC_RGUI)), std::make_pair(RightAlt, uint8_t(KC_RALT)),
    std::make_pair(RightShift, uint8_t(KC_RSFT)), std::make_pair(RightCtrl, uint8_t(KC_RCTL))));

TEST_F(Lang1Fn, HeldFunctionKeyGetsSyntheticReleaseWithoutLeakingBaseKey) {
    arm();
    press(C);
    idle_for(TAPPING_TERM + 10);
    EXPECT_EQ(count(KC_F1), 1u);
    clean(); // QMK one-shot intentionally releases immediately on consumption.
    release(C);
    EXPECT_EQ(count(KC_C), 0u);
    tap(C);
    EXPECT_EQ(count(KC_C), 1u);
    clean();
}

TEST_F(Lang1Fn, ModifierTapReleaseWithoutConsumptionKeepsFnArmed) {
    arm();
    press(S);
    idle_for(TAPPING_TERM + 10);
    release(S);
    EXPECT_EQ(get_mods(), 0);
    EXPECT_TRUE(is_oneshot_layer_active());
    EXPECT_EQ(count(KC_F4), 0u);
    tap(C);
    EXPECT_EQ(count(KC_F1), 1u);
    clean();
}

TEST_F(Lang1Fn, FnOutranksAlreadyActiveAutomouseLayerAndPreservesIt) {
    layer_on(4);
    arm();
    EXPECT_EQ(get_highest_layer(layer_state), fn_layer);
    tap(C);
    EXPECT_EQ(count(KC_F1), 1u);
    EXPECT_TRUE(layer_state_is(4));
    EXPECT_EQ(get_highest_layer(layer_state), 4);
    clean();
}

TEST_F(Lang1Fn, AutomouseActivationAfterArmingCannotShadowFn) {
    arm();
    layer_on(4);
    EXPECT_EQ(get_highest_layer(layer_state), fn_layer);
    tap(C);
    EXPECT_EQ(count(KC_F1), 1u);
    EXPECT_TRUE(layer_state_is(4));
    clean();
}

TEST_F(Lang1Fn, UnusedOneShotTimesOutWithoutSendingAnyKey) {
    arm();
    idle_for(ONESHOT_TIMEOUT + 10);
    clean();
    EXPECT_TRUE(reports.empty());
    // Avoid C's intentional automouse overlap; W is a plain base key.
    tap(W);
    EXPECT_EQ(count(KC_W), 1u);
    EXPECT_EQ(count(KC_F7), 0u);
    clean();
}

TEST_F(Lang1Fn, OrdinaryKeyCancelsPendingFnAndNextKeyUsesBase) {
    arm();
    tap(Plain);
    EXPECT_EQ(count(KC_Y), 1u);
    clean();
    tap(W);
    EXPECT_EQ(count(KC_W), 1u);
    EXPECT_EQ(count(KC_F7), 0u);
    clean();
}

TEST_F(Lang1Fn, ThumbTapCancelsPendingFnAndStillSendsLang1) {
    arm();
    tap(Thumb);
    idle_for(TAPPING_TERM + 10);
    EXPECT_EQ(count(KC_LNG1), 1u);
    clean();
}

TEST_F(Lang1Fn, GloballyDisabledOneShotsNeverLatchFn) {
    oneshot_disable();
    tap(Thumb);
    idle_for(10);
    tap(Thumb);
    idle_for(TAPPING_TERM + 10);
    EXPECT_EQ(count(KC_LNG1), 2u);
    clean();
    oneshot_enable();
}

TEST_F(Lang1Fn, HeldHomeRowModifierReleasesCleanlyAfterFnTimeout) {
    arm();
    press(F);
    idle_for(TAPPING_TERM + 10);
    EXPECT_TRUE(is_oneshot_layer_active());
    EXPECT_EQ(get_mods(), MOD_BIT(KC_LGUI));
    idle_for(ONESHOT_TIMEOUT + 10);
    EXPECT_FALSE(layer_state_is(fn_layer));
    EXPECT_EQ(get_mods(), MOD_BIT(KC_LGUI));
    release(F);
    EXPECT_EQ(count(KC_F6), 0u);
    clean();
}
