#ifndef __ESP8266_H__
#define __ESP8266_H__
#include "sys.h"

void esp8266_receive_data(void);
void esp8266_init(uint32_t baudrate);
uint8_t esp8266_send_command(char *cmd, char *res);
void esp8266_test(void);

#define ESP8266_RX_BUF_SIZE     128
#define ESP8266_TX_BUF_SIZE     64

#define ESP8266_EOK            0
#define ESP8266_ERROR          1
#define ESP8266_ETIMEOUT       2
#define ESP8266_EINVAL         3

//工作模式
#define ESP8266_STA_MODE          1
#define ESP8266_AP_MODE           2
#define ESP8266_STA_AP_MODE       3

//链接模式
#define ESP8266_SINGLE_CONNECTION       0
#define ESP8266_MULTI_CONNECTION        1


#define WIFI_SSID          "Ten O'clock"
#define WIFI_PWD           "hujiao1020"

#define TCP_SERVICE_IP         "mqtts.heclouds.com"
#define TCP_SERVICE_PORT       "1883"


void esp8266_uart_init(uint32_t baudrate);
uint8_t esp8266_wait_receive(void);
void esp8266_receive_data(void);
void esp8266_send_data(char *data, uint16_t len);
uint16_t esp8266_copy_rxdata(char *data);


#endif