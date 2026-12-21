#include "dht11.h"
#include "delay.h"
#include "string.h"
#include "stdio.h"


uint8_t dht11_data[5] = {0};

void dht11_gpio_input(void)
{
    //初始化GPIO
    GPIO_InitTypeDef gpio_initstruct;
    
    gpio_initstruct.Mode=GPIO_MODE_INPUT;
    
    gpio_initstruct.Pin=DHT11_PIN; 
    /*
    因为DHT11给DATA引脚已经内置了一个4.7-10K的上拉电阻了如果再设置MCU的输入模式是上拉模式
    就会导致两个电阻并联，虽然最终的阻值会很小但DHT11的时序是微秒级要求很高
    下拉电阻也不行当MCU为下拉  DHT11读取mcu的高电平 但由于下拉 会死死把电平接地 
    而外部DHT仅仅是4.7-10k电阻干不动mcu内的30-50k 
    自然得不到自己想要的电平信息，由于没有给句柄初始化的参数那就不需要配置上拉或下拉如果要配置就是浮空模式
    */
    //gpio_initstruct.Pull=GPIO_PULLUP;
    
    gpio_initstruct.Speed=GPIO_SPEED_FREQ_HIGH;
    
    //打开GPIOA引脚的时钟，此处是开启GPIOA外设的时钟
    DHT11_CLK_ENABLE;
    //
    HAL_GPIO_Init(DHT11_PORT, &gpio_initstruct);
}


void dht11_gpio_output(void)
{
    //初始化GPIO
    GPIO_InitTypeDef gpio_initstruct;
    
    //应该是开漏输出不知道为啥课程是推挽输出
    gpio_initstruct.Mode=GPIO_MODE_OUTPUT_PP;
    
    gpio_initstruct.Pin=DHT11_PIN; 
    /*
    因为DHT11给DATA引脚已经内置了一个4.7-10K的上拉电阻了如果再设置MCU的输入模式是上拉模式
    就会导致两个电阻并联，虽然最终的阻值会很小但DHT11的时序是微秒级要求很高
    下拉电阻也不行当MCU为下拉  DHT11读取mcu的高电平 但由于下拉 会死死把电平接地 
    而外部DHT仅仅是4.7-10k电阻干不动mcu内的30-50k 
    自然得不到自己想要的电平信息，由于没有给句柄初始化的参数那就不需要配置上拉或下拉如果要配置就是浮空模式
    */
    //gpio_initstruct.Pull=GPIO_PULLUP;
    
    gpio_initstruct.Speed=GPIO_SPEED_FREQ_HIGH;
    
    //打开GPIOA引脚的时钟，此处是开启GPIOA外设的时钟
    DHT11_CLK_ENABLE;
    //
    HAL_GPIO_Init(DHT11_PORT, &gpio_initstruct);
}


void dht11_start(void)
{
    dht11_gpio_output();
    DHT11_DQ_OUT(1);
    DHT11_DQ_OUT(0);
    delay_ms(20);
    DHT11_DQ_OUT(1);
    
    dht11_gpio_input();
    while(DHT11_DQ_IN != GPIO_PIN_RESET);    //等待DHT11拉低电平 也可以直接写while(DHT11_DQ_IN) 括号中默认就是1
    while(DHT11_DQ_IN != GPIO_PIN_SET);      //等待DHT11拉高电平  也可以直接写while(!DHT11_DQ_IN) 括号中默认就是1 所以要取反
    while(DHT11_DQ_IN != GPIO_PIN_RESET);    //等待DHT11拉低电平 也可以直接写while(DHT11_DQ_IN) 括号中默认就是1
}   
    
uint8_t dht11_read_byte(void)
{
    uint8_t temp = 0;
    uint8_t i = 0;    
    uint8_t read_data = 0;
    for(i = 0; i < 8; i++)
    {
        while(!DHT11_DQ_IN);
        delay_us(50);
        if(DHT11_DQ_IN == 1)
        {
            temp = 1;
            while(DHT11_DQ_IN != GPIO_PIN_RESET);
        }
        else
            temp = 0;
        read_data = read_data << 1;
        read_data |= temp;
    }
    return read_data;
}


void dht11_read(uint8_t *result)
{
    uint8_t i;
    dht11_start();
    dht11_gpio_input();
    
    for(i = 0; i < 5; i++)
        dht11_data[i] = dht11_read_byte();
    //校验
    if(dht11_data[0] + dht11_data[1] + dht11_data[2] + dht11_data[3] == dht11_data[4])
    {
        memcpy(result,dht11_data,4);
        printf("湿度：%d.%dRH\t",dht11_data[0],dht11_data[1]);
        printf("温度：%d.%d℃\r\n",dht11_data[2],dht11_data[3]);
    }
    delay_ms(2000);
}
