#ifndef __DHT11_H__
#define __DHT11_H__

#include "sys.h"


#define DHT11_PORT              GPIOA
#define DHT11_PIN               GPIO_PIN_5
#define DHT11_CLK_ENABLE        __HAL_RCC_GPIOA_CLK_ENABLE()

//DHT11输出模式
#define DHT11_DQ_OUT(x)         do{(x)?\
                                    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_SET):\
                                    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_RESET);\
                                  }while(0)
//DHT11输入模式
#define DHT11_DQ_IN             HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN)
                                  
                                  
void dht11_read(uint8_t *result);

#endif

