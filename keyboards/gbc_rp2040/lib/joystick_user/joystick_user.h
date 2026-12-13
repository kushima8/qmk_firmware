/* Copyright 2025 kushima8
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

/* ============================================================
 * アナログジョイスティック 3モード制御モジュール
 *
 *   JOY_MODE_DIGITAL : 4方向 仮想キー入力 (VIA 上の行/列位置で編集可能)
 *                      斜め入力 (オフ / 角度 / 軸別) で斜めは 2 方向を同時に押す
 *   JOY_MODE_MOUSE   : マウスカーソル移動 (円形デッドゾーン、可変速度)
 *   JOY_MODE_ANALOG  : ゲームパッド アナログ軸入力 (±127)
 *
 * モード状態・キャリブレーション・マウス速度はこのモジュール内部で保持。
 * 入力モード・マウス最大速度・デッドゾーンは EEPROM に自動保存する。
 * ============================================================ */

#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef JOYSTICK_ENABLE

typedef enum {
    JOY_MODE_DIGITAL = 0,
    JOY_MODE_MOUSE,
    JOY_MODE_ANALOG,
    JOY_MODE_COUNT,
} joy_mode_t;

/* 斜め入力 (デジタルモードの中の設定) */
enum {
    JOY_DIAG_OFF = 0,   /* 押すのは常に 1 方向 */
    JOY_DIAG_ANGLE,     /* 角度: 45° ずつ 8 分割 (22.5° で斜め) */
    JOY_DIAG_AXIS,      /* 軸別: もう一方の軸が斜めしきい値を超えたら追加で押す */
    JOY_DIAG_COUNT,
};

/* joy_diag_key() に渡すキーの種類 (gbc24.h の JOY_DIAG 〜 JOY_TH_RST と同じ並び) */
enum {
    JOY_DIAG_KEY_CYCLE = 0,   /* JOY_DIAG   */
    JOY_DIAG_KEY_TH_UP,       /* JOY_TH_UP  */
    JOY_DIAG_KEY_TH_DOWN,     /* JOY_TH_DN  */
    JOY_DIAG_KEY_TH_RESET,    /* JOY_TH_RST */
};

/* ---- 初期化 / 周期処理 ---- */

/* 起動時キャリブレーション (スティックに触れていないこと) */
void joy_init(void);

/* 周期ポーリング (housekeeping_task_user から呼ぶ) */
void joy_task(void);

/* ---- モード制御 ---- */

joy_mode_t joy_get_mode(void);
void       joy_set_mode(joy_mode_t mode);

/* ---- マウス最大速度 (OLED 表示・キーでの増減用) ---- */

uint8_t joy_get_mouse_speed(void);
void    joy_mouse_speed_up(void);
void    joy_mouse_speed_down(void);

/* ---- デッドゾーン (現在のモードに作用、EEPROM 永続化) ----
 * 単位は割合(%)。どのモードも倒した方向の実可動域に対する割合で、
 * 倒した距離で判定する (円形デッドゾーン)。
 * joy_deadzone_reset() も現在のモードの値だけを既定値に戻す。
 */
uint8_t joy_get_deadzone(void);
void    joy_deadzone_up(void);
void    joy_deadzone_down(void);
void    joy_deadzone_reset(void);

/* ---- 斜め入力 (EEPROM 永続化) ----
 * joy_diag_key(): JOY_DIAG はデジタルモードのときだけ、JOY_TH_* は軸別のときだけ効く。
 * joy_get_diag() は JOY_DIAG_*、joy_get_diag_th() は斜めしきい値 (%) を返す (OLED 表示用)。
 */
uint8_t joy_get_diag(void);
uint8_t joy_get_diag_th(void);
void    joy_diag_key(uint8_t key);

/* ---- キャリブレーション (JOY_CALIBRATION キー用) ----
 * 中心位置と可動域 (config.h の JOY_*_SPAN_*) を実機で測り直し、
 * EEPROM 末尾の専用領域 (config.h の JOY_CAL_EEPROM_ADDR) に保存する。
 * 保存済みなら起動時の自動センタリングは行わず保存値を使う。
 *
 *   短押し (IDLE 時)  : 開始。約 0.5 秒スティックに触らない → 中心を取得
 *                        → そのままスティックを端に当てながら 2〜3 周回す
 *   短押し (回した後) : 確定・保存。動かしていなければ中心だけ保存
 *   2 秒長押し        : 保存値を消して既定値に戻す
 *   30 秒放置         : 中断 (保存しない)
 * 計測中は通常の入力 (デジタル/マウス/アナログ) を出さない。
 * 結果は CONFIG_SHOW の center / span / calib 行で確認できる。
 */
void joy_calib_key(bool pressed);   /* process_record_user から press/release 両方で呼ぶ */
bool joy_cal_is_running(void);

/* OLED 表示用の状態。確定/失敗/リセット後は約 5 秒間だけ結果を返し、その後 IDLE に戻る */
typedef enum {
    JOY_CAL_STATUS_IDLE = 0,
    JOY_CAL_STATUS_CENTER,       /* 中心取得中 (触らない) */
    JOY_CAL_STATUS_RANGE,        /* 可動域取得中 (回す) */
    JOY_CAL_STATUS_OK,
    JOY_CAL_STATUS_CENTER_ONLY,
    JOY_CAL_STATUS_FAILED,
    JOY_CAL_STATUS_RESET,
} joy_cal_status_t;
joy_cal_status_t joy_cal_status(void);

/* ---- 設定値のテキスト出力 (CONFIG_SHOW キー用) ----
 * 現在のモード / マウス最大速度 / 3 モード分のデッドゾーン / EEPROM 保存状態を
 * 1 項目 1 行でキー入力としてホストへタイプする (先頭行 "GBC24 joystick")。
 * US / JIS どちらの配列でも同じ文字になる記号だけを使う。
 */
void    joy_send_status(void);

/* ---- 入力表示アプリ (GBC24 Viewer) 向けの状態出力 ----
 * p から始まる領域に、現在の状態 (6 バイト) / 設定 (20 バイト) / 設定値の範囲 を書き込む。
 * 並びは gbc24.h の「GBC24 Viewer プロトコル」を参照。
 */
void    joy_viewer_state(uint8_t *p);
void    joy_viewer_config(uint8_t *p);
void    joy_viewer_info(uint8_t *p);   /* 設定値の範囲 (18 バイト) */

#endif /* JOYSTICK_ENABLE */
