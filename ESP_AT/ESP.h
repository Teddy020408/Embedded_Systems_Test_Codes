#ifndef _H_ESP_
#define _H_ESP_

#include "pico/stdlib.h"

#define BAUD_RATE 115200

#define RX_BUF_BITS    10
#define RX_BUF_SIZE    (1u << RX_BUF_BITS)

#define MAX_QUEUE 20

#define MAX_RX_LINE_SIZE 300

#define WIFI_SSID       "WIFI_SSID"
#define WIFI_PASSWORD   "WIFI_PASSWORD"

typedef enum{
    STATE_INIT_AT,
    STATE_INIT_RST,
    STATE_INIT_CWMODE,
    STATE_INIT_CWJAP,
    STATE_INIT_CIPMUX,
    STATE_INIT_CIPSERVER,
    STATE_INIT_CIFSR,
    STATE_IDLE,
    STATE_HTTP_WAIT_HEADER,
    STATE_HTTP_SEND_PROMPT,
    STATE_HTTP_SEND_DATA,
    STATE_HTTP_CLOSE
} ESP_STATE;

typedef struct {
    const uint8_t *data;
    uint32_t       len;
    uint8_t        waiting;
} tx_job_t;

typedef struct{
    uart_inst_t *uart;
    uint8_t rx_pin;
    uint8_t tx_pin;

    ESP_STATE state;
    uint8_t cmd_sent;

    uint8_t tx_dma_chan;
    uint8_t rx_dma_chan;

    char rx_buff[RX_BUF_SIZE] __attribute__((aligned(RX_BUF_SIZE)));;

    tx_job_t queue[MAX_QUEUE];
    uint8_t queue_id;
    uint8_t tx_busy;

    repeating_timer_t rx_timer;
    int rx_tail;
    char rx_line[MAX_RX_LINE_SIZE];
    uint8_t rx_line_len;

    char ip[16];
    char html_payload[8192];

    uint8_t active_conn_id;
}ESP;

void esp_init();

void uart_dma_send(uint8_t *data, uint32_t len);


#endif