/* Copyright 2022 kushima8
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include "quantum.h"
#include "lib/gbc/gbc.h" /* トラックボール用キーコード BALL_CFG_RST 〜 SCRL_SNAP_FRE (QK_KB_0 〜 15) */

/* ジョイスティック用・共通キーコード。VIA/Remap の gbc24.json (customKeycodes) と
 * 同じ並びで、処理は gbc24.c の process_record_kb() が行う。
 * どのキーマップからも QMK_KEYBOARD_H 経由で使える。 */
enum gbc24_keycodes {
    JOY_DIGI = QK_KB_16, /* ジョイスティック → デジタル 4 方向 */
    JOY_MOUS,            /* ジョイスティック → マウス */
    JOY_ANLG,            /* ジョイスティック → アナログ (ゲームパッド軸) */
    JOY_SPD_UP,          /* マウス最大速度 上げる */
    JOY_SPD_DN,          /* マウス最大速度 下げる */
    JOY_DZ_UP,           /* 現在のモードのデッドゾーン 広げる (鈍くする) */
    JOY_DZ_DN,           /* 現在のモードのデッドゾーン 狭める (敏感にする) */
    JOY_DZ_RST,          /* 現在のモードのデッドゾーンを既定値に戻す */
    CONFIG_SHOW,         /* 現在の設定値をテキストとしてタイプ出力 (QK_KB_24) */
    JOY_CALIBRATION,     /* キャリブレーション 短押し:開始/確定 長押し:リセット (QK_KB_25) */
    JOY_DIAG,            /* 斜め入力 切替 オフ → 角度 → 軸別 (デジタルモードのときだけ) (QK_KB_26) */
    JOY_TH_UP,           /* 斜めしきい値 上げる (斜めに入りにくく、軸別のときだけ) (QK_KB_27) */
    JOY_TH_DN,           /* 斜めしきい値 下げる (斜めに入りやすく、軸別のときだけ) (QK_KB_28) */
    JOY_TH_RST,          /* 斜めしきい値 リセット (25%、軸別のときだけ) (QK_KB_29) */
};

/* ============================================================
 * GBC24 Viewer プロトコル (config.h の GBC24_VIEWER_ENABLE)
 *
 * PC から Raw HID (Usage Page 0xFF60 / Usage 0x61、32 バイト) で
 *   [0]=0x47 'G'  [1]=0x42 'B'  [2]=コマンド
 * を送ると、同じ 32 バイトに値を入れて返す。VIA/Vial が使わない先頭バイトを
 * 使うので、既存のコマンドとは衝突しない。
 * 16 ビット値はすべてリトルエンディアン。書いていない場所は 0。
 *
 * Vial 版では、状態 (コマンド 0x01) はアンロック中だけ読める。Vial 標準の
 * マトリクステスターと同じ扱いで、PC 上のソフトが入力を勝手に読み取るのを防ぐ。
 * ロック中は共通部分だけを返し ([4] の bit7 が 1)、[5] 以降はすべて 0 になる。
 * 設定 (コマンド 0x02) はロック中でも読める (Vial のキーマップ読み出しと同じ)。
 * QMK 版 (VIA / Remap) にはロックの仕組みがないので、常に読める
 * (VIA 標準のマトリクステスターと同じ)。
 *
 * 応答の共通部分
 *   [0][1][2] 要求と同じ   [3] プロトコル版 (GBC24_VIEWER_VERSION)
 *   [4] 構成  bit0 ジョイスティック構成 / bit1 トラックボール構成
 *             bit7 Vial がロック中 (状態は読めない。アンロックすると 0 になる)
 *
 * コマンド 0x01 (状態。入力表示用に高い頻度で読む)
 *   [5..9]  マトリクス 行 0〜4 (bit n = 列 n が押されている)
 *   [10] 有効なレイヤー (bit n = レイヤー n)   [11] 既定レイヤー (同)
 *   [12] 修飾キー (QMK の get_mods())
 *   [13] ダイヤル 時計回りの累計回数 (0〜255 で一周)   [14] 反時計回り (同)
 *   [22] 進行中のタップダンスの番号 + 1 (0 = なし)
 *   [23] その状態  bit0-5 タップ回数 / bit6 押している / bit7 確定済み (ホールド中など)
 *        ([22][23] はタップダンスが有効の構成だけ。それ以外は 0)
 *   ジョイスティック構成
 *     [16] 下位 4bit 入力モード (0 デジタル / 1 マウス / 2 アナログ)
 *          上位 4bit キャリブレーション状態 (joy_cal_status_t)
 *     [17] デジタルモードで押している方向 bit0 上 / bit1 右 / bit2 下 / bit3 左
 *          (斜めでは 2 つ。例: 右上 = 3。版 1 は 0 なし / 1 上 / 2 右 / 3 下 / 4 左 の数)
 *     [18,19] X の ADC 生値  [20,21] Y の ADC 生値 (10bit、0〜1023)
 *             倒し量は設定応答の中心と距離から PC 側で計算する:
 *               差 = 生値 - 中心、倒し量 = 差 / (差が負なら X- / 正なら X+ の距離)
 *             1.0 で倒し切り。X は右、Y は上が正 (ファームと同じ計算)
 *   トラックボール構成
 *     [16] bit0 スクロールモード / bit1 オートマウスレイヤー有効 / bit2 センサー検出
 *     [18,19] センサー X の累計移動量  [20,21] Y (0〜65535 で一周。差分を使う)
 *
 * コマンド 0x02 (設定。ときどき読めばよい)
 *   ジョイスティック構成
 *     [5] 入力モード  [6] マウス最大速度
 *     [7][8][9] デッドゾーン % (デジタル / マウス / アナログ)
 *     [10] bit0 キャリブレーション保存済み / bit1 可動域も実測値
 *          上位 4bit 直前のキャリブレーション結果
 *     [11,12] 中心 X  [13,14] 中心 Y (ADC 値)
 *     [15..22] 中心から端までの距離 X-, X+, Y-, Y+
 *     [23] 斜め入力 (0 オフ / 1 角度 / 2 軸別)   [24] 斜めしきい値 %
 *   トラックボール構成
 *     [5] CPI / 100   [6] スクロール除数 (1〜7、実際は 1/2^(n-1))
 *     [7] スクロールスナップ (0 縦 / 1 横 / 2 フリー)
 *     [8] bit0 現在の設定が EEPROM に保存済み
 *     [9] オートマウスレイヤー有効 (0/1)  [10] 対象レイヤー番号
 *     [11,12] オートマウスレイヤーが戻るまでの時間 (ms)
 *
 * コマンド 0x03 (ファームの情報。接続時に一度読めばよい。ロック中でも読める)
 *   [5] マイコン (0 ATmega32U4 / 1 RP2040 / 255 その他)
 *   [6] 機能  bit0 OLED / bit1 タップダンス / bit2 ワンショット / bit3 オートマウスレイヤー
 *   [7] ビルドした年 - 2000  [8] 月  [9] 日  [10] 時  [11] 分
 *   ジョイスティック構成 (設定値の範囲)
 *     [12][13][14][15] マウス最大速度の 下限 / 上限 / キー 1 回の増減 / 既定値
 *     [16][17][18] デッドゾーン % デジタルの 下限 / 上限 / 既定値
 *     [19][20][21] 同 マウス   [22][23][24] 同 アナログ
 *     [25] デッドゾーンのキー 1 回の増減 %
 *     [26][27][28][29] 斜めしきい値 % の 下限 / 上限 / 既定値 / キー 1 回の増減
 *   トラックボール構成 (設定値の範囲)
 *     [12] CPI / 100 の既定値   [13] 同 上限
 *     [14] スクロール除数の既定値   [15] 同 上限
 *     [16,17] オートマウスレイヤーの時間 (ms) 下限  [18,19] 上限  [20,21] 既定値
 *     [22] 同 キー 1 回の増減 (ms)
 *     [23] オートマウスレイヤーが反応する移動量 (1/100 インチ)
 *
 * 未対応のコマンドには [0]=0xFF (id_unhandled) を返す。
 * ============================================================ */
#define GBC24_VIEWER_ID0     0x47
#define GBC24_VIEWER_ID1     0x42
/* Vial 版 Pro Micro (ATmega32U4) のジョイスティック構成で OLED 表示ありのもの
 * (vial_gbc24_joystick_TDoff_OLEDon.hex) はフラッシュに入りきらないため、
 * CONFIG_SHOW (設定値のテキスト出力) を入れない。キーは割り当てられるが、押しても何も起きない。
 * 設定は液晶と GBC24 Viewer で確認する。OLED なし・タップダンスありの構成
 * (vial_gbc24_joystick_TDon_OLEDoff.hex) と、ほかの構成には入る。 */
#if defined(__AVR__) && defined(VIAL_ENABLE) && defined(JOYSTICK_ENABLE) && defined(OLED_ENABLE)
#    define GBC24_NO_CONFIG_SHOW
#endif

#define GBC24_VIEWER_VERSION 2   /* 2: 斜め入力 (状態 [17] を方向の印に、設定 [23][24]・情報 [26]〜[29] を追加) */
#define GBC24_VIEWER_CMD_STATE  0x01
#define GBC24_VIEWER_CMD_CONFIG 0x02
#define GBC24_VIEWER_CMD_INFO   0x03
#define GBC24_VIEWER_POINTING_OFFSET_INFO   12 /* 情報応答: ポインティング入力の先頭 */
#define GBC24_VIEWER_POINTING_OFFSET_STATE  16 /* 状態応答: ポインティング入力の先頭 */
#define GBC24_VIEWER_POINTING_OFFSET_CONFIG 5  /* 設定応答: ポインティング入力の先頭 */

/* This is a shortcut to help you visually see your layout.
 *
 * The first section contains all of the arguments representing the physical
 * layout of the board and position of the keys.
 *
 * The second converts the arguments into a two-dimensional array which
 * represents the switch matrix.
 */
/* 物理配置順。J17/J25/J26/J34/J43 はジョイスティック (上/左/右/下) と押し込みの
 * 仮想マトリクス位置 (lib/joystick_user の dir_matrix_pos、gbc24.c の JOY_SW_*)。
 * VIA/Vial の gbc24.json / vial.json と同じ 30 位置。 */
#define LAYOUT( \
    K00, K01, K02, K03, K10, K11, K12, \
    K13, K20, K21, K22, K23, K30, K31, \
         K32, K33, K50, K51, K52,                 J17, \
              K53, K60, K61,                 J25, J43, J26, \
                                  K40,            J34, \
                                       K41, K42 \
) \
{ \
    { K00,   K01,   K02,   K03,   K50,   K51,   K52,   K53 }, \
    { K10,   K11,   K12,   K13,   K60,   K61,   KC_NO, J17 }, \
    { K20,   K21,   K22,   K23,   KC_NO, J25,   J26,   KC_NO }, \
    { K30,   K31,   K32,   K33,   J34,   KC_NO, KC_NO, KC_NO }, \
    { K40,   K41,   K42,   J43,   KC_NO, KC_NO, KC_NO, KC_NO }  \
}

