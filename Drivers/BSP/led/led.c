#include "led.h"
#include "sys.h"


//初始化GPIO
void led_init(void)
{
    //初始化GPIO
    GPIO_InitTypeDef gpio_initstruct;
    
    gpio_initstruct.Mode=GPIO_MODE_OUTPUT_PP;
    
    gpio_initstruct.Pin=GPIO_PIN_8 | GPIO_PIN_9; 
    
    gpio_initstruct.Pull=GPIO_PULLUP;
    
    gpio_initstruct.Speed=GPIO_SPEED_FREQ_HIGH;
    

    
    
    //打开GPIOB引脚的时钟，此处是开启GPIOB外设的时钟，因为LED1接在GPIOB分组
    __HAL_RCC_GPIOB_CLK_ENABLE();
    //
    HAL_GPIO_Init(GPIOB, &gpio_initstruct);
    
    
    //关闭LED
    led1_off();
    led2_off();
    
    
}

//点亮LED1
void led1_on(void)
{
    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_8,GPIO_PIN_RESET);
}

//熄灭LED1
void led1_off(void)
{
    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_8,GPIO_PIN_SET);
}

//翻转LED1的状态
void led1_toggle(void)
{
    HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_8);
}





//点亮LED2
void led2_on(void)
{
    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_9,GPIO_PIN_RESET);
}

//熄灭LED2
void led2_off(void)
{
    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_9,GPIO_PIN_SET);
}

//翻转LED1的状态
void led2_toggle(void)
{
    HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_9);
}

