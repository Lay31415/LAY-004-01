/*
 * LAY-004-01 - RP2040-based replacement board for beatmania DJ MAIN turntable subboard
 * Copyright (C) 2025 Lay31415
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

// デバッグ出力はCMakeの-DDEBUG_BUILD=ONで制御
#ifdef DEBUG
#include <stdio.h>
#endif

#include "pico/stdlib.h"
#include "LAY-004-01.pio.h"

// ピン定義
#define SPI_MISO_PIN    19
#define SPI_SCK_PIN     18
#define SPI_CS_PIN      17
#define SPI_MOSI_PIN    16

// v1.0
// #define TT2L_PIN        2
// #define TT2R_PIN        3
// #define TT1L_PIN        4
// #define TT1R_PIN        5

// v1.1
#define TT1L_PIN        2
#define TT1R_PIN        3
#define TT2L_PIN        4
#define TT2R_PIN        5
#define FALL_FLAG_PIN   6
#define LEFT_FLAG_PIN   7
#define TT1INC_PIN      10
#define TT1DEC_PIN      11
#define TT2INC_PIN      12
#define TT2DEC_PIN      13

// タイマー・ポーリング間隔定数
#define BUTTON_POLLING_INTERVAL_MS  10
#define DEBUG_MESSAGE_INTERVAL_MS   1000

// グローバル変数
volatile uint8_t response_table[256] __attribute__((section(".time_critical")));  // 応答テーブル配列（直接操作）
volatile uint8_t received_data;  // 受信データ
volatile bool spi_transaction_active = false;  // SPI取引状態

// テーブル内のアドレス定義
#define TT1_ADDRESS 0x07
#define TT2_ADDRESS 0x0F
#define DUMMY 0xFE

// PIO設定
PIO pio = pio0;
uint sm = 0;

// PIOプログラムをロードして設定
void setup_spi_slave_pio() {
    // プログラムをPIOにロード
    uint offset = pio_add_program(pio, &spi_slave_mode3_program);
    // PIOステートマシンを初期化
    spi_slave_mode3_program_init(pio, sm, offset, SPI_MISO_PIN, SPI_MOSI_PIN, SPI_SCK_PIN, SPI_CS_PIN);
}

// SPI通信処理（高速割り込み）- 8bit単位処理
void __isr __time_critical_func(spi_irq_handler)() {
    // if (pio_sm_is_rx_fifo_empty(pio, sm)) return;
    
    if (!spi_transaction_active) {
        // 上位8bit（アドレス）受信完了
        // if (!spi_slave_tx_fifo_full(pio, sm)) {
        // 応答テーブルからデータを取得して送信キューにセット
        pio_sm_put(pio, sm, response_table[spi_slave_get_byte(pio, sm)] << 24);
        // }
        spi_transaction_active = true;  // 取引中フラグ
    } else {
        // 下位8bit（データ）受信完了
        received_data = spi_slave_get_byte(pio, sm);
        
        // 次の取引に備えて最初のダミーバイト（0xFE）を準備
        if (!pio_sm_is_tx_fifo_full(pio, sm)) {
            pio_sm_put(pio, sm, DUMMY << 24);
        }
        spi_transaction_active = false;  // 取引完了
    }
}

// GPIO割り込みハンドラ（ロータリーエンコーダー処理）
void __isr encoder_gpio_callback(uint gpio, uint32_t events) {
    // SPIよりも低い優先度で実行される
    bool tt1l = gpio_get(TT1L_PIN);
    bool tt1r = gpio_get(TT1R_PIN);
    bool tt2l = gpio_get(TT2L_PIN);
    bool tt2r = gpio_get(TT2R_PIN);
    bool fall_flag = !gpio_get(FALL_FLAG_PIN);
    bool left_flag = !gpio_get(LEFT_FLAG_PIN);
    
    // どのピンが変化したかによって処理を分岐
    switch (gpio) {
        case TT1R_PIN:
            if (events & GPIO_IRQ_EDGE_RISE) {
                // TT1R立ち上がり
                if (tt1l) response_table[TT1_ADDRESS]--; else response_table[TT1_ADDRESS]++;
            } else if ((events & GPIO_IRQ_EDGE_FALL) && fall_flag) {
                // TT1R立ち下がり（FALL_FLAG有効時）
                if (tt1l) response_table[TT1_ADDRESS]++; else response_table[TT1_ADDRESS]--;
            }
            break;
            
        case TT2R_PIN:
            if (events & GPIO_IRQ_EDGE_RISE) {
                // TT2R立ち上がり
                if (tt2l) response_table[TT2_ADDRESS]--; else response_table[TT2_ADDRESS]++;
            } else if ((events & GPIO_IRQ_EDGE_FALL) && fall_flag) {
                // TT2R立ち下がり（FALL_FLAG有効時）
                if (tt2l) response_table[TT2_ADDRESS]++; else response_table[TT2_ADDRESS]--;
            }
            break;
            
        case TT1L_PIN:
            if (left_flag) {
                if (events & GPIO_IRQ_EDGE_RISE) {
                    // TT1L立ち上がり（LEFT_FLAG有効時）
                    if (tt1r) response_table[TT1_ADDRESS]++; else response_table[TT1_ADDRESS]--;
                } else if ((events & GPIO_IRQ_EDGE_FALL) && fall_flag) {
                    // TT1L立ち下がり（LEFT_FLAG && FALL_FLAG有効時）
                    if (tt1r) response_table[TT1_ADDRESS]--; else response_table[TT1_ADDRESS]++;
                }
            }
            break;
            
        case TT2L_PIN:
            if (left_flag) {
                if (events & GPIO_IRQ_EDGE_RISE) {
                    // TT2L立ち上がり（LEFT_FLAG有効時）
                    if (tt2r) response_table[TT2_ADDRESS]++; else response_table[TT2_ADDRESS]--;
                } else if ((events & GPIO_IRQ_EDGE_FALL) && fall_flag) {
                    // TT2L立ち下がり（LEFT_FLAG && FALL_FLAG有効時）
                    if (tt2r) response_table[TT2_ADDRESS]--; else response_table[TT2_ADDRESS]++;
                }
            }
            break;
    }
}

// ボタン処理
void process_buttons() {
    if (!gpio_get(TT1INC_PIN)) response_table[TT1_ADDRESS]++;
    if (!gpio_get(TT1DEC_PIN)) response_table[TT1_ADDRESS]--;
    if (!gpio_get(TT2INC_PIN)) response_table[TT2_ADDRESS]++;
    if (!gpio_get(TT2DEC_PIN)) response_table[TT2_ADDRESS]--;
}

// タイマー割り込み
bool __time_critical_func(timer_callback)(repeating_timer_t *rt) {
    (void)rt;  // 未使用パラメータ警告を回避
    process_buttons();
    return true;
}

int main() {
#ifdef DEBUG
    stdio_init_all();
#endif
    
    // 応答テーブル初期化（全て0xFFで初期化）
    for (int i = 0; i < 256; i++) {
        response_table[i] = 0xFF;
    }
    response_table[TT1_ADDRESS] = 0xF0;  // TT1初期値
    response_table[TT2_ADDRESS] = 0x80;  // TT2初期値

    // GPIO初期化（すべてプルアップ有効）
    const uint input_pins[] = {
        TT1L_PIN, TT1R_PIN, TT2L_PIN, TT2R_PIN,
        FALL_FLAG_PIN, LEFT_FLAG_PIN,
        TT1INC_PIN, TT1DEC_PIN, TT2INC_PIN, TT2DEC_PIN
    };
    for (unsigned int i = 0; i < sizeof(input_pins)/sizeof(input_pins[0]); i++) {
        gpio_init(input_pins[i]);
        gpio_set_dir(input_pins[i], GPIO_IN);
        gpio_pull_up(input_pins[i]);
    }
    
    // SPI PIO設定
    setup_spi_slave_pio();
    
    // PIO割り込み設定（最高優先度）
    pio_set_irq0_source_enabled(pio, pis_sm0_rx_fifo_not_empty, true);
    irq_set_exclusive_handler(PIO0_IRQ_0, spi_irq_handler);
    irq_set_priority(PIO0_IRQ_0, 0);  // 最高優先度
    irq_set_enabled(PIO0_IRQ_0, true);
    
    // ロータリーエンコーダーGPIO割り込み設定（SPIより低い優先度）
    // コールバックは1回のみ設定
    gpio_set_irq_enabled_with_callback(TT1L_PIN, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true, &encoder_gpio_callback);
    // 残りは同じコールバックを使用するため gpio_set_irq_enabled のみ
    gpio_set_irq_enabled(TT1R_PIN, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true);
    gpio_set_irq_enabled(TT2L_PIN, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true);
    gpio_set_irq_enabled(TT2R_PIN, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true);
    
    // GPIO割り込み優先度をSPIより低く設定
    irq_set_priority(IO_IRQ_BANK0, 1);  // SPI(0)より低い優先度
    
    // 初期送信データをセット（最初のダミーバイト0xFE）
    spi_slave_put_byte(pio, sm, DUMMY);
    
    // ボタンポーリングタイマー設定
    repeating_timer_t timer;
    add_repeating_timer_ms(-BUTTON_POLLING_INTERVAL_MS, timer_callback, NULL, &timer);

    // メインループ
    while (1) {
        #ifdef DEBUG
            // デバッグメッセージ表示
            printf("TT1:%3d TT2:%3d", response_table[TT1_ADDRESS], response_table[TT2_ADDRESS]);
            printf(" FALL:%1d LEFT:%1d", !gpio_get(FALL_FLAG_PIN), !gpio_get(LEFT_FLAG_PIN));
            printf(" TT1+:%1d TT1-:%1d TT2+:%1d TT2-:%1d", !gpio_get(TT1INC_PIN), !gpio_get(TT1DEC_PIN), !gpio_get(TT2INC_PIN), !gpio_get(TT2DEC_PIN));
            printf("\n");
        #endif
        sleep_ms(DEBUG_MESSAGE_INTERVAL_MS);
    }
    
    return 0;
}