// main.c — RP2040 UART<->UART flash bridge for ESP32-C6
//
// PC side (CP2102) is connected to RP2040 GPIO12/13 (UART0)
// ESP side is connected per datasheet:
// RP2040 GPIO4 -> ESP32-C6 RXD (UART1 TX)
// RP2040 GPIO5 <- ESP32-C6 TXD (UART1 RX)
// RP2040 GPIO15 -> ESP32-C6 RESET (active LOW)
// RP2040 GPIO14 -> ESP32-C6 BOOT/MODE (LOW during reset release => download mode)
//
// This firmware makes a transparent UART0<->UART1 bridge so you can run:
// esptool.py --chip esp32c6 -p COMxx -b 115200 flash_id
// on the COM port of the CP2102.

#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/uart.h"
#include "hardware/gpio.h"

// ----- PC/CP2102 side -----
#define PC_UART     uart0
#define PC_TX_PIN   0 // RP2040 TX -> CP2102 RX
#define PC_RX_PIN   1 // RP2040 RX <- CP2102 TX

// ----- ESP side -----
#define ESP_UART    uart1
#define ESP_TX_PIN  4  // RP2040 TX -> ESP RXD
#define ESP_RX_PIN  5  // RP2040 RX <- ESP TXD
#define ESP_RST_PIN 14 // active LOW

// Keep both sides same baud for a dumb bridge.
#define BRIDGE_BAUD 115200

static void uart_setup(uart_inst_t *u, uint tx_pin, uint rx_pin, uint32_t baud) {
    uart_init(u, baud);
    gpio_set_function(tx_pin, GPIO_FUNC_UART);
    gpio_set_function(rx_pin, GPIO_FUNC_UART);
    uart_set_format(u, 8, 1, UART_PARITY_NONE);
    uart_set_fifo_enabled(u, true);
}

static void esp_boot_pins_init(void) {
    gpio_init(ESP_RST_PIN);
    gpio_set_dir(ESP_RST_PIN, GPIO_OUT);
    gpio_put(ESP_RST_PIN, 1); // not in reset
}

// Force ESP32-C6 ROM download mode.
static void esp_force_download_mode(void) {
    gpio_put(ESP_RST_PIN, 0);
    sleep_ms(80);
    gpio_put(ESP_RST_PIN, 1);
    sleep_ms(50);
    // keep ESP_MODE_PIN low intentionally
}

static inline void pump(uart_inst_t *src, uart_inst_t *dst) {
    while (uart_is_readable(src)) {
        uint8_t c = uart_getc(src);
        uart_putc_raw(dst, c);
    }
}

int main(void) {
    stdio_init_all();
    sleep_ms(100);

    esp_boot_pins_init();

    // Setup both UARTs
    uart_setup(PC_UART, PC_TX_PIN, PC_RX_PIN, BRIDGE_BAUD);
    uart_setup(ESP_UART, ESP_TX_PIN, ESP_RX_PIN, BRIDGE_BAUD);

    // Put ESP in download mode so esptool can connect immediately
    esp_force_download_mode();

    // Transparent bridge loop
    while (1) {
        pump(PC_UART, ESP_UART);  // PC -> ESP
        pump(ESP_UART, PC_UART);  // ESP -> PC
        tight_loop_contents();
    }
}