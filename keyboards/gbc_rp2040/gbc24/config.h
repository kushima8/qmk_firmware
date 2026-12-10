/*
Copyright 2022 kushima8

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

//#include "config_common.h"

/* USB Device descriptor parameter */
//#define VENDOR_ID    0x3938
//#define PRODUCT_ID   0x3635
//#define DEVICE_VER   0x0001
//#define MANUFACTURER kushima8
//#define PRODUCT      GBC24

/* key matrix size */
#define MATRIX_ROWS 5
#define MATRIX_COLS (4 * 2)  // duplex matrix

// VIA config
#define DYNAMIC_KEYMAP_LAYER_COUNT 4

/*
 * Keyboard Matrix Assignments
 *
 * Change this to how you wired your keyboard
 * COLS: AVR pins used for columns, left to right
 * ROWS: AVR pins used for rows, top to bottom
 * DIODE_DIRECTION: COL2ROW = COL = Anode (+), ROW = Cathode (-, marked on diode)
 *                  ROW2COL = ROW = Anode (+), COL = Cathode (-, marked on diode)
 *
 */
#define MATRIX_ROW_PINS { GP4, GP5, GP6, GP7, GP8 }
#define MATRIX_COL_PINS { GP9, GP29, GP28, GP10 }
//#define UNUSED_PINS

/* COL2ROW, ROW2COL */
//#define DIODE_DIRECTION COL2ROW
//#define DIODE_DIRECTION CUSTOM_MATRIX
/*
 * Split Keyboard specific options, make sure you have 'SPLIT_KEYBOARD = yes' in your rules.mk, and define SOFT_SERIAL_PIN.
 */
//#define SOFT_SERIAL_PIN D2  // or D1, D2, D3, E6

/* Rotary encoder define*/
#define ENCODERS_PAD_A { GP0 }
#define ENCODERS_PAD_B { GP1 }
#define ENCODER_RESOLUTION 6

/* ---- アナログジョイスティック構成 (POINTING_INPUT = joystick) ---- */
#ifdef JOYSTICK_ENABLE
#    define JOY_X_PIN GP27
#    define JOY_Y_PIN GP26

/* ---- ジョイスティック押し込みスイッチ ----
 * GP19 をプルアップ入力、GP18 を GND 代わりの Low 出力として読み取り、
 * duplex_scan_raw_post_kb() (gbc24.c) で生マトリクスの仮想位置
 * (JOY_SW_ROW, JOY_SW_COL) に合流させる。これにより通常キーと同じ
 * デバウンス・起動処理を通り、VIA/Vial からは従来どおり (4,3) として見える。
 *
 * 旧実装は DIP スイッチ機能 (DIP_SWITCH_PINS) 経由で action_exec() を
 * 直接呼んでいたため、デバウンスなし・起動時に幽霊リリース・GND 側ピンの
 * 初期化が最初の読み取りに間に合わない、という問題があった。
 *
 * トラックボール構成では GP18(SCK)/GP19(MOSI) を SPI が使うため、
 * このブロックは JOYSTICK_ENABLE ごと無効になる。
 */
#    define JOY_SW_PIN     GP19
#    define JOY_SW_GND_PIN GP18
#    define JOY_SW_ROW     4
#    define JOY_SW_COL     3
#    define JOYSTICK_BUTTON_COUNT 32
#    define JOYSTICK_AXIS_COUNT 2
#    define JOYSTICK_AXIS_RESOLUTION 10

/* ---- カバーによる可動域制限 (端の ADC 絶対値) ----
 * カバーに当たって止まる位置の ADC 生値 (10bit)。この位置の 97% 手前まで
 * 倒すと HID 軸値が 1.00 / -1.00 になる。中心 (静止位置) は起動時に自動取得し、
 * 「中心から端までの距離」はそのたびに計算し直す (静止位置は挿し直すたびに
 * 20 カウント以上動くが、端は ±3 カウントで再現するため)。
 *
 * MIN = ADC 値が減る方向の端 / MAX = 増える方向の端。
 * 値は 2026-11-05 のキャリブレーション 6 回分の実測 (端はすべて ±3 以内):
 *   X: 248 〜 787、Y: 223 〜 737 (静止位置は X 519〜544、Y 487〜506 でばらつく)
 * 4 つとも未定義にすると 0〜1023 (理論フルスケール) を仮定する。
 * 実機ごとの値は JOY_CALIBRATION で測って EEPROM に保存できる (こちらが優先)。
 */
#    define JOY_X_MIN 248
#    define JOY_X_MAX 787
#    define JOY_Y_MIN 223
#    define JOY_Y_MAX 737

/* ---- キャリブレーション値の保存領域 (JOY_CALIBRATION キー) ----
 * EEPROM 末尾の JOY_CAL_EEPROM_SIZE バイトを確保する。VIA/Vial のマクロ
 * バッファは末尾まで使う設計なので、DYNAMIC_KEYMAP_EEPROM_MAX_ADDR を
 * 同じ量だけ手前に下げる (マクロバッファが 16 バイト縮むだけで、
 * 既存のキーマップ / マクロの先頭アドレスは変わらない)。
 *
 * この領域はトラックボール構成でも確保する (下の #endif の後ろで定義)。
 * EEPROM の配置が 2 つの構成で同じになり、トラックボール用のファームウェアを
 * 使っている間にマクロなどで上書きされない。
 */
#endif

#define JOY_CAL_EEPROM_SIZE 16
#define DYNAMIC_KEYMAP_EEPROM_MAX_ADDR (TOTAL_EEPROM_BYTE_COUNT - 1 - JOY_CAL_EEPROM_SIZE)
#define JOY_CAL_EEPROM_ADDR (DYNAMIC_KEYMAP_EEPROM_MAX_ADDR + 1)

/* ---- PMW3360 トラックボール構成 (POINTING_INPUT = trackball) ----
 * ジョイスティック接続部を交換してトラックボールモジュールを装着する。
 * SPI はハードウェア SPI (SPI0) を使用 (KB2040 換算):
 *   SCK  = GP18 (旧 B1)
 *   MOSI = GP19 (旧 B2)
 *   MISO = GP20 (旧 B3)
 *   NCS  = GP26 (旧 F7。JOY_Y と同じピンを流用)
 */
#ifdef POINTING_DEVICE_ENABLE
#    define SPI_DRIVER   SPID0
#    define SPI_SCK_PIN  GP18
#    define SPI_MOSI_PIN GP19
#    define SPI_MISO_PIN GP20
#    define PMW3360_NCS_PINS { GP26 }

/* ---- オートマウスレイヤー (AML) ----
 * トラックボール構成 (【B】= POINTING_DEVICE_ENABLE) のときのみ有効。
 * ジョイスティック構成 (【A】) ではこのブロックごと無効になる。
 */
#    define POINTING_DEVICE_AUTO_MOUSE_ENABLE
#    define AUTO_MOUSE_DEFAULT_LAYER 3
#    define AUTO_MOUSE_TIME 650
//#    define AUTO_MOUSE_DELAY 200
//#    define AUTO_MOUSE_DEBOUNCE 25


/* pmw3360 ドライバの QMK バージョン互換対応は drivers/pmw3360 側で行う
 * (pmw3360.h が stddef.h と、QMK 0.22 向けの gpio_set_pin_output エイリアスを持つ)。
 * config.h にハックは置かない。 */
#endif

//#define LED_NUM_LOCK_PIN B0
//#define LED_CAPS_LOCK_PIN B1
//#define LED_SCROLL_LOCK_PIN B2
//#define LED_COMPOSE_PIN B3
//#define LED_KANA_PIN B4

//#define BACKLIGHT_PIN B7
//#define BACKLIGHT_LEVELS 3
//#define BACKLIGHT_BREATHING

//#define WS2812_DI_PIN D3
//#ifdef RGBLIGHT_ENABLE
//#    define RGBLED_NUM 1
//#    define RGBLIGHT_HUE_STEP 8
//#    define RGBLIGHT_SAT_STEP 8
//#    define RGBLIGHT_VAL_STEP 8
//#    define RGBLIGHT_LIMIT_VAL 255 /* The maximum brightness level */
//#    define RGBLIGHT_SLEEP  /* If defined, the RGB lighting will be switched off when the host goes to sleep */
/*== all animations enable ==*/
//#    define RGBLIGHT_ANIMATIONS
/*== or choose animations ==*/
//#    define RGBLIGHT_EFFECT_BREATHING
//#    define RGBLIGHT_EFFECT_RAINBOW_MOOD
//#    define RGBLIGHT_EFFECT_RAINBOW_SWIRL
//#    define RGBLIGHT_EFFECT_SNAKE
//#    define RGBLIGHT_EFFECT_KNIGHT
//#    define RGBLIGHT_EFFECT_CHRISTMAS
//#    define RGBLIGHT_EFFECT_STATIC_GRADIENT
//#    define RGBLIGHT_EFFECT_RGB_TEST
//#    define RGBLIGHT_EFFECT_ALTERNATING
/*== customize breathing effect ==*/
/*==== (DEFAULT) use fixed table instead of exp() and sin() ====*/
//#    define RGBLIGHT_BREATHE_TABLE_SIZE 256      // 256(default) or 128 or 64
/*==== use exp() and sin() ====*/
//#    define RGBLIGHT_EFFECT_BREATHE_CENTER 1.85  // 1 to 2.7
//#    define RGBLIGHT_EFFECT_BREATHE_MAX    255   // 0 to 255
//#endif

/* Debounce reduces chatter (unintended double-presses) - set 0 if debouncing is not needed */
#define DEBOUNCE 5

/* define if matrix has ghost (lacks anti-ghosting diodes) */
//#define MATRIX_HAS_GHOST

/* Mechanical locking support. Use KC_LCAP, KC_LNUM or KC_LSCR instead in keymap */
//#define LOCKING_SUPPORT_ENABLE   // メカニカルロックキー非対応 (4 構成で統一)
/* Locking resynchronize hack */
//#define LOCKING_RESYNC_ENABLE

/* If defined, GRAVE_ESC will always act as ESC when CTRL is held.
 * This is useful for the Windows task manager shortcut (ctrl+shift+esc).
 */
//#define GRAVE_ESC_CTRL_OVERRIDE

/*
 * Force NKRO
 *
 * Force NKRO (nKey Rollover) to be enabled by default, regardless of the saved
 * state in the bootmagic EEPROM settings. (Note that NKRO must be enabled in the
 * makefile for this to work.)
 *
 * If forced on, NKRO can be disabled via magic key (default = LShift+RShift+N)
 * until the next keyboard reset.
 *
 * NKRO may prevent your keystrokes from being detected in the BIOS, but it is
 * fully operational during normal computer usage.
 *
 * For a less heavy-handed approach, enable NKRO via magic key (LShift+RShift+N)
 * or via bootmagic (hold SPACE+N while plugging in the keyboard). Once set by
 * bootmagic, NKRO mode will always be enabled until it is toggled again during a
 * power-up.
 *
 */
//#define FORCE_NKRO

/*
 * Feature disable options
 *  These options are also useful to firmware size reduction.
 */

/* disable debug print */
//#define NO_DEBUG

/* disable print */
//#define NO_PRINT

/* disable action features */
//#define NO_ACTION_LAYER
//#define NO_ACTION_TAPPING
//#define NO_ACTION_ONESHOT

/* disable these deprecated features by default */
//#define NO_ACTION_MACRO
//#define NO_ACTION_FUNCTION

/* Bootmagic Lite key configuration */
//#define BOOTMAGIC_LITE_ROW 0
//#define BOOTMAGIC_LITE_COLUMN 0

#if !defined(LAYER_STATE_8BIT) && !defined(LAYER_STATE_16BIT) && !defined(LAYER_STATE_32BIT)
#    define LAYER_STATE_8BIT
#endif

//#ifdef RGBLIGHT_ENABLE
//#    define RGBLIGHT_EFFECT_BREATHING
//#    define RGBLIGHT_EFFECT_RAINBOW_MOOD
//#    define RGBLIGHT_EFFECT_RAINBOW_SWIRL
//#    define RGBLIGHT_MODE_SNAKE
//#    define RGBLIGHT_MODE_KNIGHT
//#    define RGBLIGHT_MODE_CHRISTMAS
//#    define RGBLIGHT_MODE_STATIC_GRADIENT
//#    define RGBLIGHT_EFFECT_RGB_TEST
//#    define RGBLIGHT_MODE_ALTERNATING
//#    define RGBLIGHT_MODE_TWINKLE
//#endif

#define TAP_CODE_DELAY 5

/* ---- 入力表示アプリ (GBC24 Viewer) 向けの状態応答 ----
 * 配信画面などに入力を表示する PC アプリが、Raw HID (VIA/Vial と同じ経路) で
 * キー・ダイヤル・スティック・レイヤー・各種設定を読み取れるようにする。
 * Vial 版では、入力の状態はアンロック中だけ読める (マトリクステスターと同じ)。
 * 問い合わせに応答するだけで、アプリを使わない間は何も送らない。
 * 4 構成 (QMK/Vial x AVR/RP2040) とも同じ内容を返す。
 * この行をコメントアウトすると機能ごとなくなる (AVR の Vial 版で約 450 バイト減る)。
 * 仕様は gbc24.h の「GBC24 Viewer プロトコル」を参照。
 */
#define GBC24_VIEWER_ENABLE

/* define RP2040 boot	 */
#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET // Activates the double-tap behavior
#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET_TIMEOUT 200U // Timeout window in ms in which the double tap can occur.

/* OLED フォント: 英数字と記号 (0x20-0x7E) だけの 95 文字 (gbc24_font.c)。
 * 4 構成 (QMK/Vial x AVR/RP2040) 共通。AVR 版のフラッシュ節約のため。 */
#define OLED_FONT_H "keyboards/gbc_rp2040/gbc24/gbc24_font.c"
#define OLED_FONT_START 0x20
#define OLED_FONT_END 0x7E
