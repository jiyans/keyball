# Keyball39

![Keyball39](../../../../keyball39/doc/rev1/images/kb39_001.jpg)

A split keyboard with 39 vertically staggered keys and 34mm track ball.

* Keyboard Maintainer: [@Yowkees](https://twitter.com/Yowkees)
* Hardware Supported: Keyball39 PCB, ProMicro
* Hardware Availability:
    * <https://shop.yushakobo.jp/products/5357>
    * <https://shirogane-lab.net/items/64b8f8693ee3fd0045280190>

Make example for this keyboard (after setting up your build environment):

    make keyball/keyball39:default

See the [build environment setup](https://docs.qmk.fm/#/getting_started_build_tools) and the [make instructions](https://docs.qmk.fm/#/getting_started_make_guide) for more information. Brand new to QMK? Start with our [Complete Newbs Guide](https://docs.qmk.fm/#/newbs).

## Special keycodes

See [Special Keycode](../lib/keyball/keycodes.md) file.

## `jjs` keymap: home-row Shift

S and L remain tap-for-letter, hold-for-Shift keys, with a 150 ms hold deadline.
Completing another key's tap while Shift is still held can resolve the chord
earlier (QMK per-key permissive hold). A quick rolling letter pair such as `si`
or `li` remains plain text when S/L is released first, before the hold deadline.
Pressing another key alone does not immediately activate Shift.

Numeric/Fn Shift mod-taps retain the original 200 ms deadline, while still
supporting release-aware modifier chords. Other home-row modifiers and LANG1
also retain their original deadlines.

## `jjs` keymap: Space/layer hold

Space taps still type spaces. Holding it activates layer 2 after the normal
200 ms deadline, or earlier when another key's tap completes while Space is
still held. Thus a quick Space-hold + S chord can type `4` without an extra
pause. Releasing Space first preserves ordinary Space-then-letter typing.

Only this key disables quick-tap repeat: tapping Space and then quickly
pressing/holding it starts a fresh layer-hold decision rather than forcing
another space. Two deliberate taps still produce two spaces.

On layer 2, Space types a plain space, comma and period keep their base-layer
positions, and the LANG2 thumb key types Backspace.

Tap-then-hold no longer auto-repeats spaces; other keys retain their existing
quick-tap repeat behavior. Shift and LANG1 policies are independent of this change.

## `jjs` keymap: LANG1 navigation

Hold LANG1 for right-hand navigation:

| Base position | Action |
| --- | --- |
| H | Home |
| J | Page Down |
| K | Page Up |
| L | End |

M carries the `S(KC_INT1)` symbol previously on H; comma types comma.
The Space/number layer retains its H/J/K/L arrow keys.

Automatic mouse layer 4 leaves H/J/K/L transparent, so it does not override
these navigation keys. On the mouse layer, tap I for middle-click or hold I
while moving the trackball to scroll. K has no separate mouse-button binding.

## `jjs` keymap: Caps Word

Hold Space (the rightmost left-hand thumb) and tap the bottom-left key directly
below Z (base-layer Ctrl, physical position L30), then release both keys, to
toggle Caps Word. This replaces Escape at that position on the number layer.
Space-layer A still taps Escape; LANG1's symbols and navigation remain unchanged.

Letters are capitalized while digits, underscores, and Backspace continue the
word. On a US layout, the Space/number layer's B (`-`) types `_` while Caps Word
is active, so no extra Shift is needed for identifiers such as `SOME_CONSTANT`.
Space, Enter, other word-ending keys, or five seconds of inactivity end the mode.
The same Space + bottom-left Ctrl chord also turns it off explicitly.

Hold S or L as Shift first, then use the same Space + bottom-left key chord to
toggle ordinary Caps Lock instead. Let the dual-role home-row key resolve as
Shift before activating the chord. Shift is temporarily removed from the Caps
Lock tap and restored afterward. Caps Word is turned off; Caps Lock stays on
across spaces and pauses until the Shift-modified chord is used again.

Holding Space to access the number layer preserves Caps Word; tapping it ends the word.
Caps Word does not turn on host Caps Lock or convert spaces into underscores.

## `jjs` keymap: LANG1 and one-shot function keys

The LANG1 thumb has three actions:

- **Single tap:** release LANG1 to send a language tap after the 200 ms tapping
  decision. Pressing another key after release completes the pending tap first.
- **Hold/chord:** hold the existing symbols/function layer 1, then release it
  when the thumb is released. Another key pressed while LANG1 is still down
  activates layer 1 immediately; X/B symbol chords need no 200 ms pause.
  Release LANG1 before typing when you intend a language switch rather than
  a symbol chord.
- **Double tap:** release both taps within the tapping term to arm one-shot Fn
  layer 5, without sending LANG1. The next non-modifier key consumes Fn, and
  ordinary typing then resumes. A tap followed by a hold sends the first LANG1
  and holds layer 1 instead.

Fn positions are named by their base-layer letters:

| Base position | Fn tap |
| --- | --- |
| C, V, B | F1, F2, F3 |
| S, D, F | F4, F5, F6 |
| W, E, R | F7, F8, F9 |
| T | F10 |
| X | F11 |
| G | F12 |

X and G are the nearby extra positions for F11/F12. Holding S/D/F still produces
Shift/Alt/GUI, and holding A still produces Ctrl; right-hand home-row modifiers
also retain their roles. Modifier presses and held mod-taps do not consume Fn.
They can be held before or after the double tap:

- Hold A for Ctrl, hold D for Alt, then tap B for **Ctrl+Alt+F3** (Linux console
  3). Double-tap LANG1 again and tap V with Ctrl+Alt for **Ctrl+Alt+F2** to return
  to console 2, if that is where the graphical session runs.
- Hold A for Ctrl, hold S for Shift, then tap D for **Ctrl+Shift+F5**.

When starting home-row holds after arming Fn, let each hold settle for the
tapping term before the function-key tap. Fn function taps use QMK's native
one-shot release behavior: the function key is released immediately when the
one-shot is consumed, even if its physical key remains down.

Unused Fn expires after 5 seconds. Any non-modifier key cancels/consumes it;
for example, a single LANG1 thumb tap cancels Fn and still sends LANG1. If QMK
one-shots have been globally disabled, a double tap sends two LANG1 taps instead
of leaving a persistent Fn layer. Fn layer 5 takes priority over automatic mouse
layer 4. Numeric layer 2, scroll/settings layer 3, LANG2, and the middle-button
tap/scroll-hold behavior are unchanged.

### Build without flashing or replacing existing firmware

Run from the QMK firmware checkout whose `keyboards/keyball` points to this
repository. With the QMK CLI, AVR GCC/binutils, AVR libc, Python dependencies,
and GNU Make available:

```sh
qmk compile -kb keyball/keyball39 -km jjs -t hex -e BUILD_DIR=.build-lang1-fn
```

This checkout also supplies an AVR-only Nix environment and `.venv/bin/qmk`.
The shell exposes libusb to PyUSB for bootloader discovery when flashing:

```sh
nix-shell --arg arm false --arg teensy false --run \
  'qmk compile -kb keyball/keyball39 -km jjs -t hex -e BUILD_DIR=.build-lang1-fn'
```

The artifact is `.build-lang1-fn/keyball_keyball39_jjs.hex`. Selecting `hex`
avoids QMK's default copy-to-root step, preserving existing root firmware files.
The command does not flash. Do not add a `flash` target or use a global clean.

Before flashing, run `avr-size .build-lang1-fn/keyball_keyball39_jjs.elf` in the
AVR shell. The `text + data` total must not exceed **28,672 bytes** on this
Caterina board; `bss` is RAM, not flash. The HEX-only target does not enforce
this size limit.

### Native host acceptance tests

The isolated harness uses QMK's existing GoogleTest framework and compiles
`jjs/lang1_fn.h` and `jjs/tap_hold.h` with the native tap-dance, mod-tap, and
one-shot engine. It neither copies the production implementation nor substitutes
a state-machine mock. It requires GNU Make, host GCC with C++ support, pthreads,
and the populated QMK `lib/googletest` submodule; no AVR compiler or device is needed.

From the QMK checkout:

```sh
make -r -R -f builddefs/build_test.mk \
  TEST=lang1_fn TEST_OUTPUT=lang1_fn \
  TEST_PATH=keyboards/keyball/keyball39/keymaps/jjs/tests \
  FULL_TESTS=lang1_fn BUILD_DIR=.build-lang1-fn-tests SILENT=false COLOR=false
.build-lang1-fn-tests/test/lang1_fn.elf
```

Coverage focuses on LANG1 tap/hold and one-shot transitions, modifier chords and
release cleanup, mouse-layer priority, and the Shift/Space timing regressions.
Mouse-layer overlap is activated directly; physical trackball motion and
hardware scrolling are not simulated. Key mappings are not exhaustively retested.
