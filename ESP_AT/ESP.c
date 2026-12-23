#include "hardware/uart.h"
#include "hardware/gpio.h"
#include "hardware/dma.h"
#include "pico/time.h"
#include <string.h>

#include <stdio.h>
#include <stdlib.h>
#include "pico/stdlib.h"

#include "ESP.h"
#include "test.h"
#include "index_html.h"

extern volatile ESP esp;

extern volatile int channel;
extern volatile int volume;


void get_ip(const char *line){
    const char *prefix_ip = "+CIFSR:STAIP,\"";    
    
    char *start = strstr(line, prefix_ip);
    start += strlen(prefix_ip);

    char *end = strchr(start, '"');
    if (end == NULL) { return; }

    uint8_t input_offset = 0;

    for(int i = 0; i < 4; i++){
        uint8_t num_len = 0;
        for(int j = 0; j < 3; j++){
            if(start[input_offset + j] != '.'){
                num_len++;
            }
            else{
                j = 3;
            }
        }

        for (int j = 0; j < 3; j++){
            if ( 3 - num_len > j){
                esp.ip[(i * 4) + j] = '0';
            }
            else{
                esp.ip[(i * 4) + j] = start[input_offset];
                input_offset++;
            }
        }
        esp.ip[(i + 1) * 4 - 1] = '.';
        input_offset++;
    }

    esp.ip[15] = '\0';
}

void Pars_HTML_Data(const char *line){
    bool is_api = false;
    bool Channel_reply = false;
    bool Volume_reply = false;
    char api_text[30];
    char *p;

    if ((p = strstr(line, "GET /kanaal?n=")) != NULL) {
        int n = atoi(p + strlen("GET /kanaal?n="));
        set_kanaal(n);
        is_api = true;
        Channel_reply = true;
    }
    else if ((p = strstr(line, "GET /volume?v=")) != NULL) {
        int n = atoi(p + strlen("GET /volume?v="));
        set_volume(n);
        is_api = true;
        Volume_reply = true;
    } 
    else if (strstr(line, "GET /status")) {
        is_api = true;
    }

    if (is_api){
        char *txt;
        if (Channel_reply){
            snprintf(api_text, 30, "%d", channel);
            txt = api_text;
        }
        else if (Volume_reply){
            snprintf(api_text, 30, "%d%%", volume);
            txt = api_text;
        }
        else{
            snprintf(api_text, 30, "{\"kanaal\": %d, \"volume\": %d}", channel, volume);
            txt = api_text;
        }

        snprintf(esp.html_payload, sizeof(esp.html_payload),
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/plain\r\n"
            "Cache-Control: no-store\r\n"
            "Content-Length: %d\r\n"
            "Connection: close\r\n\r\n"
            "%s",
            (int)strlen(txt), txt);
    }
    else{
        static char body[3072];
        snprintf(body, sizeof(body), INDEX_HTML,
            channel ,channel ,volume ,volume);

        snprintf(esp.html_payload, sizeof(esp.html_payload),
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/html\r\n"
            "Content-Length: %d\r\n"
            "Connection: close\r\n\r\n"
            "%s\r\n",
            (int)strlen(body), body);
    }
}

void rx_line_callback(const char *line, uint32_t len){
    //printf("%s\n", line);
    (void)len;

    switch (esp.state) {
        case STATE_INIT_AT:
            if (!esp.cmd_sent) {
                uart_dma_send("AT\r\n", 4);
                esp.cmd_sent = true;
                break;
            } 
            else if (strstr(line, "OK") || strstr(line, "ready")) {
                esp.state = STATE_INIT_RST;
                esp.cmd_sent = false;
            }
            else {break;}

        case STATE_INIT_RST:
            if (!esp.cmd_sent) {
                uart_dma_send("AT+RST\r\n", 8);
                esp.cmd_sent = true;
                break;
            } 
            else if (strstr(line, "ready")) {
                esp.state = STATE_INIT_CWMODE;
                esp.cmd_sent = false;
            }
            else {break;}

        case STATE_INIT_CWMODE:
            if (!esp.cmd_sent) {
                uart_dma_send("AT+CWMODE=1\r\n", 13);
                esp.cmd_sent = true;
                break;
            } 
            else if (strstr(line, "OK")) {
                esp.state = STATE_INIT_CWJAP;
                esp.cmd_sent = false;
            }
            else {break;}

        case STATE_INIT_CWJAP:
            if (!esp.cmd_sent) {
                uart_dma_send("AT+CWJAP=\"" WIFI_SSID"\",\"" WIFI_PASSWORD "\"\r\n", 16 + strlen(WIFI_SSID) + strlen(WIFI_PASSWORD));
                esp.cmd_sent = true;
                break;
            } 
            else if (strstr(line, "OK")) {
                esp.state = STATE_INIT_CIPMUX;
                esp.cmd_sent = false;
            }
            else {break;}
        
        case STATE_INIT_CIPMUX:
            if (!esp.cmd_sent) {
                uart_dma_send("AT+CIPMUX=1\r\n", 13);
                esp.cmd_sent = true;
                break;
            } 
            else if (strstr(line, "OK")) {
                esp.state = STATE_INIT_CIPSERVER;
                esp.cmd_sent = false;
            }
            else {break;}

        case STATE_INIT_CIPSERVER:
            if (!esp.cmd_sent) {
                uart_dma_send("AT+CIPSERVER=1,80\r\n", 19);
                esp.cmd_sent = true;
                break;
            } 
            else if (strstr(line, "OK")) {
                esp.state = STATE_INIT_CIFSR;
                esp.cmd_sent = false;
            }
            else{break;}

        case STATE_INIT_CIFSR:
            if (!esp.cmd_sent) {
                uart_dma_send("AT+CIFSR\r\n", 10);
                esp.cmd_sent = true;
                break;
            }
            else if (strstr(line, "+CIFSR:STAIP,\"")){
                get_ip(line);
            } 
            else if (strstr(line, "OK")) {
                esp.state = STATE_IDLE;
                esp.cmd_sent = false;
            }
            break;
        case STATE_IDLE:
            char *ipd = strstr(line, "+IPD,");
            if (ipd && strchr(ipd, ':')) {
                esp.active_conn_id = ipd[5] - '0';
                Pars_HTML_Data(line);
                esp.state = STATE_HTTP_WAIT_HEADER;
            }
            break;

        case STATE_HTTP_WAIT_HEADER:
            if (line[0] == '\r' || line[0] == '\n') {
                esp.state = STATE_HTTP_SEND_PROMPT;
                esp.cmd_sent = false;
            }
            else{
                break;
            }
        
        case STATE_HTTP_SEND_PROMPT:
            if (!esp.cmd_sent) {
                static char cmd[20];
                snprintf(cmd, sizeof(cmd), "AT+CIPSEND=%d,%d\r\n", esp.active_conn_id, (int)strlen(esp.html_payload));
                uart_dma_send(cmd, strlen(cmd)); 
                esp.cmd_sent = true;
                break;
            } else if (strstr(line, ">")) {
                esp.state = STATE_HTTP_SEND_DATA;
                esp.cmd_sent = false;
            }
            else {
                break;
            }

        case STATE_HTTP_SEND_DATA:
            if (!esp.cmd_sent) {
                uart_dma_send(esp.html_payload, strlen(esp.html_payload));
                esp.cmd_sent = true;
                break;
            } else if (strstr(line, "SEND OK")) {
                esp.state = STATE_HTTP_CLOSE;
                esp.cmd_sent = false;
            }
            else {
                break;
            }

        case STATE_HTTP_CLOSE:
            if (!esp.cmd_sent) {
                static char cmd[20];
                snprintf(cmd, sizeof(cmd), "AT+CIPCLOSE=%d\r\n", esp.active_conn_id);
                uart_dma_send(cmd, strlen(cmd));
                esp.cmd_sent = true;
            } else if (strstr(line, "OK") || strstr(line, "ERROR")) {
                esp.state = STATE_IDLE;
                esp.cmd_sent = false;
            }
            break;


        default:
            break;
    }
}

void tx_start(tx_job_t *job){
    dma_channel_set_read_addr(esp.tx_dma_chan, job->data, false);
    dma_channel_set_trans_count(esp.tx_dma_chan, job->len, true);
    job->waiting = 0;
}

void uart_dma_send(uint8_t *data, uint32_t len) {
    if (esp.tx_busy){
        esp.queue[esp.queue_id].data = data;
        esp.queue[esp.queue_id].len = len;
        esp.queue[esp.queue_id].waiting = 1;
        esp.queue_id++;
    }
    else{
        esp.tx_busy = 1;
        esp.queue[0].data = data;
        esp.queue[0].len = len;
        esp.queue_id++;
        tx_start(&esp.queue[0]);
    }
}

static void dma_irq1_handler(void) {
    if (dma_channel_get_irq1_status(esp.tx_dma_chan)) {
        dma_channel_acknowledge_irq1(esp.tx_dma_chan);
        
        if (esp.queue[esp.queue_id].waiting){
            tx_start(&esp.queue[esp.queue_id]);
        }
        else {
            esp.queue_id = 0;
            esp.tx_busy = 0;
        }
    }
    if (dma_channel_get_irq1_status(esp.rx_dma_chan)) {
        // Count ran out. Restart; write address is untouched
        // so the ring keeps going where it was.
        dma_channel_acknowledge_irq1(esp.rx_dma_chan);
        dma_channel_set_trans_count(esp.rx_dma_chan, 100000000, true);
    }
}

bool rx_poll_cb(struct repeating_timer *t) {
    (void)t;
    uint8_t rx_line_overflow = 0;

    uint32_t head = ((uintptr_t)dma_channel_hw_addr(esp.rx_dma_chan)->write_addr
                - (uintptr_t)esp.rx_buff) & (RX_BUF_SIZE - 1);

    while (esp.rx_tail != head){
        char ch = (char)esp.rx_buff[esp.rx_tail];
        esp.rx_tail = (esp.rx_tail + 1) & (RX_BUF_SIZE - 1);

        if (esp.rx_line_len < MAX_RX_LINE_SIZE - 1){
            esp.rx_line[esp.rx_line_len] = ch;
            esp.rx_line_len++;
        }
        else{
            rx_line_overflow = 1;
        }

        if (ch == '\n' || ch == '>'){
            if (!rx_line_overflow){
                esp.rx_line[esp.rx_line_len] = '\0';
                rx_line_callback(esp.rx_line, esp.rx_line_len);
            }
            esp.rx_line_len = 0;
        }

    }
    return true;
}

void esp_init(){
    esp.state = STATE_INIT_AT;
    esp.tx_busy = 0;
    esp.rx_tail = 0;
    esp.queue_id = 0;

    for (int i = 0; i < MAX_QUEUE; i++){
        esp.queue[i].waiting = 0;
    }

    // UART init
    uart_init(esp.uart, BAUD_RATE);
    gpio_set_function(esp.tx_pin, GPIO_FUNC_UART);
    gpio_set_function(esp.rx_pin, GPIO_FUNC_UART);
    uart_set_hw_flow(esp.uart, false, false);
    uart_set_fifo_enabled(esp.uart, true);

    uart_get_hw(esp.uart)->dmacr |= UART_UARTDMACR_TXDMAE_BITS | UART_UARTDMACR_RXDMAE_BITS;

    // DMA init
    esp.tx_dma_chan = dma_claim_unused_channel(true);
    esp.rx_dma_chan = dma_claim_unused_channel(true);

    dma_channel_config c_tx = dma_channel_get_default_config(esp.tx_dma_chan);
    dma_channel_config c_rx = dma_channel_get_default_config(esp.rx_dma_chan);

    channel_config_set_transfer_data_size(&c_tx, DMA_SIZE_8);
    channel_config_set_transfer_data_size(&c_rx, DMA_SIZE_8);
    
    channel_config_set_read_increment(&c_tx, true);
    channel_config_set_read_increment(&c_rx, false);

    channel_config_set_write_increment(&c_tx, false);
    channel_config_set_write_increment(&c_rx, true);

    channel_config_set_ring(&c_rx, true, RX_BUF_BITS);   // true = wrap the WRITE address

    channel_config_set_dreq(&c_tx, uart_get_dreq(esp.uart, true));
    channel_config_set_dreq(&c_rx, uart_get_dreq(esp.uart, false));

    
    dma_channel_configure(esp.tx_dma_chan, &c_tx, &uart_get_hw(esp.uart)->dr, NULL, 0, false);
    dma_channel_configure(esp.rx_dma_chan, &c_rx, esp.rx_buff, &uart_get_hw(esp.uart)->dr,
                          100000000, true);        // start right away


    dma_channel_set_irq1_enabled(esp.tx_dma_chan, true);
    dma_channel_set_irq1_enabled(esp.rx_dma_chan, true);

    irq_set_exclusive_handler(DMA_IRQ_1, dma_irq1_handler);
    irq_set_enabled(DMA_IRQ_1, true);


    // Timer to parse the incoming data
    add_repeating_timer_us(-2000, rx_poll_cb, NULL, (repeating_timer_t *)&esp.rx_timer);

    esp.cmd_sent = 1;
    uart_dma_send("AT\r\n", 4);
}
