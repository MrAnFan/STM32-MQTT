#include "sys.h"


void stm32_clock_init(uint32_t plln)
{
    
    //初始化HAL的状态
    HAL_StatusTypeDef ret=HAL_ERROR;
    //RCC内部/外部振荡器（HSE、HSI、LSE和LSI）配置结构定义
    RCC_OscInitTypeDef rcc_osc_init={0};
    
    
    //振荡器的来源类型，此处是HSE(外部高速时钟信号)
    rcc_osc_init.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    //设置HSE的状态，这里是开启->因为使用的振荡器类型是HSE
    rcc_osc_init.HSEState = RCC_HSE_ON;
    //设置HSE的预分频系数，根据<STM32中文参考手册时钟数>查看得知是1分频
    rcc_osc_init.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    //设置PLL(锁相环)的倍频系数，此处将函数的参数传入
    rcc_osc_init.PLL.PLLMUL = plln;
    //设置锁相环的时钟信号来源，此处是来源HSE即外部高速时钟信号根据<STM32中文参考手册时钟数>查看得知
    rcc_osc_init.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    //设置锁相环的状态，此处是开启
    rcc_osc_init.PLL.PLLState=RCC_PLL_ON;
    
    
    //振荡器的时钟配置即HSE、HSI、LSE、LSI等
    ret = HAL_RCC_OscConfig(&rcc_osc_init);
    
    //如果振荡器配置错误程序就一直卡死 
    if(ret !=HAL_OK)
    {
        while(1);
    }
    
    // RCC系统、AHB和APB总线时钟配置结构定义
    RCC_ClkInitTypeDef rcc_clk_init={0};
    //设置系统时钟的来源，此处是PLLCLK来自锁相环时钟
    rcc_clk_init.SYSCLKSource= RCC_SYSCLKSOURCE_PLLCLK;
    //要设置参数的时钟此处是全部时钟即系统时钟、AHB分频、APB1/2分频
    rcc_clk_init.ClockType = (RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2);
    //设置AHB的分频系数，此处是1分频
    rcc_clk_init.AHBCLKDivider = RCC_SYSCLK_DIV1;
    //设置APB1的分频系数，此处是2分频
    rcc_clk_init.APB1CLKDivider = RCC_HCLK_DIV2;
    //设置APB2的分频系数，此处是1分频
    rcc_clk_init.APB2CLKDivider = RCC_HCLK_DIV1;
    
    //RCC系统、AHB和APB总线时钟配置结构定义,FLASH_LATENCY_2为两个等待周期 查看<TM32中文参考手册嵌入式内存的内存读取>
    ret = HAL_RCC_ClockConfig(&rcc_clk_init, FLASH_LATENCY_2);
    if(ret != HAL_OK)
    {
        while(1);
    }       
    
}