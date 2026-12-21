#include "sys.h"
#include "uart1.h"
#include "delay.h"
#include "led.h"
#include "dht11.h"
#include "esp8266.h"
#include "onenet.h"


int main(void)
{
    //初始化HAL库
    HAL_Init();
    //设置时钟，72MHz
    stm32_clock_init(RCC_PLL_MUL9);
    led_init();
    uart1_init(115200);
    esp8266_init(115200);
    mqtt_init(); 
    printf("hello world\r\n");
    
    
    printf("MQTT初始化...\r\n");
    mqtt_init();
    printf("MQTT连接...\r\n");
    mqtt_connect(MQTT_ClientID, MQTT_UserName, MQTT_PassWord);
    
    uint8_t data_send[512] = {0};
    uint8_t dht11_data[4] = {0};
    while(1)
    {
        memset(dht11_data, 0, sizeof(dht11_data));
        dht11_read(dht11_data);
        sprintf((char *)data_send,"{\"id\":\"1386772172\",\"version\":\"1.0\",\"params\":{\"CurrentTemperature\":{\"value\":%d.%d},\"CurrentHumidity\":{\"value\":%d.%d}}}",
            dht11_data[2], dht11_data[3], dht11_data[0], dht11_data[1]);
        
        mqtt_publish_data(POST_TOPIC,(char *)data_send,0);
        delay_ms(3000);
        printf("\r\n~~~~~~~~~~~~~~~~~~~~~~~~发送心跳包~~~~~~~~~~~~~~~~~~~~~~~~\r\n");
        mqtt_send_heart();
        printf("\r\n~~~~~~~~~~~~~~~~~~~~~~~~发送心跳包结束~~~~~~~~~~~~~~~~~~~~~~~~\r\n");
    }
}   


