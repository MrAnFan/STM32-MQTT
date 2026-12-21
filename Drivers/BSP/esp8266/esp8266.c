#include "esp8266.h"
#include "string.h"
#include "stdio.h"
#include "delay.h"
#include "stdarg.h"

UART_HandleTypeDef esp8266_handle = {0};

//接收数据的缓冲区
uint8_t esp8266_rx_buff[ESP8266_RX_BUF_SIZE];

uint8_t esp8266_tx_buf[ESP8266_TX_BUF_SIZE];

//计数器/上一次的数据
uint16_t esp8266_cnt = 0,esp8266_cntPre;
//读取的长度
uint16_t esp8266_rx_len = 0;


void esp8266_uart_init(uint32_t baudrate)
{
    //串口地址
    esp8266_handle.Instance = USART2;
    //波特率
    esp8266_handle.Init.BaudRate = baudrate;
    //数据宽度
    esp8266_handle.Init.WordLength = UART_WORDLENGTH_8B;
    //停止位
    esp8266_handle.Init.StopBits = UART_STOPBITS_1;
    //校验位
    esp8266_handle.Init.Parity = UART_PARITY_NONE;
    //硬件流控制模式
    esp8266_handle.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    //模式全双工模式
    esp8266_handle.Init.Mode = UART_MODE_TX_RX;
    
    HAL_UART_Init(&esp8266_handle);
}



//void HAL_UART_MspInit(UART_HandleTypeDef *huart)
//{
//    if(huart->Instance == USART1)
//    {
//        __HAL_RCC_USART1_CLK_ENABLE();
//        __HAL_RCC_GPIOA_CLK_ENABLE();
//        
//        //初始化GPIO
//        GPIO_InitTypeDef gpio_initstruct;
//        //看中文参考手册外设的GPIO配置此处配置的是串口的TX
//        gpio_initstruct.Mode=GPIO_MODE_AF_PP;
//        
//        gpio_initstruct.Pin=GPIO_PIN_9; 
//        
//        gpio_initstruct.Pull=GPIO_PULLUP;
//        
//        gpio_initstruct.Speed=GPIO_SPEED_FREQ_HIGH; 

//        HAL_GPIO_Init(GPIOA, &gpio_initstruct);
//        
//        
//                
//        //看中文参考手册外设的GPIO配置此处配置的是串口的RX
//        gpio_initstruct.Mode=GPIO_MODE_AF_INPUT;
//        
//        gpio_initstruct.Pin=GPIO_PIN_10; 

//        HAL_GPIO_Init(GPIOA, &gpio_initstruct);
//        
//        HAL_NVIC_SetPriority(USART1_IRQn,2,2);
//        
//        HAL_NVIC_EnableIRQ(USART1_IRQn);
//        //启用串口的RXNE接收中断设置的就是CR1寄存器的bit[5]RXNEIE位
//        __HAL_UART_ENABLE_IT(huart,UART_IT_RXNE);
//    }
//}
/*
因为串口接收是异步、随时可能发生的，
主程序不可能一直等着它。所以要把接收工作放到中断函数里
*/
void USART2_IRQHandler(void)
{
    //因为DR寄存器bit[8:0]是数据位
    uint8_t receive_data = 0;
    //询问 CPU：硬件有没有把移位寄存器里的新数据，转移进 DR 寄存器里？查询的是USART_SR寄存器的bit[5]
    if(__HAL_UART_GET_FLAG(&esp8266_handle,UART_FLAG_RXNE) != RESET)
    {
        if(esp8266_cnt >= sizeof(esp8266_rx_buff))
            esp8266_cnt = 0;
        //此处RDR寄存器已经有数据了CPU可以读取了，电脑上的串口助手发送给单片机 cup就可以接收
        HAL_UART_Receive(&esp8266_handle,&receive_data,1,1000);
        
        /* HAL_UART_Receive函数有超时1s阻塞接收了放在中断服务函数里不太合适。因为中断里如果阻塞等待 1000ms，可能会卡住其他中断和主程序
        uint8_t receive_data = (uint8_t)(USART1->DR & 0xFF);
        esp8266_rx_buff[esp8266_cnt++] = receive_data;
        */
        esp8266_rx_buff[esp8266_cnt++] = receive_data;
        
        //把接收到的数据又发出去 把接收到的数据发送给电脑上的串口助手
        //HAL_UART_Transmit(&esp8266_handle,&receive_data,1,1000); 
    }
}


//检测串口工作状态
uint8_t esp8266_wait_receive(void)
{
    //还没有开始
    if(esp8266_cnt == 0)
        return ESP8266_ERROR;
    //收发完成了
    if(esp8266_cnt == esp8266_cntPre)
    {
        esp8266_cnt = 0;
        return ESP8266_EOK;
    }
    esp8266_cntPre = esp8266_cnt;
    return ESP8266_ERROR;
}

////发送数据把ch数据通过串口发送到电脑端串口助手
//int fputc(int ch, FILE *f)
//{
//    //一直等待TC位有没有置为1也就是有没有发送完成 当然也可以&80 判断TXE是不是1 表示数据已经从TDR转移到发送移位寄存器了那么TDR4寄存器空了可以继续发送下一帧了
//    while((USART1->SR & 0x40) == 0);
//    //将数数据放到TDR寄存器
//    USART1->DR = (uint8_t)ch;
//    return ch;
//}


void esp8266_rx_clear(void)
{
    //清空缓冲数据
    memset(esp8266_rx_buff,0,sizeof(esp8266_rx_buff));
    //计数器归零
    esp8266_rx_len = 0;
}


//将接收的数据发送到串口助手查看,可以理解为esp8266[服务器]发送到MCU
void esp8266_receive_data(void)
{
    //判断数据是不是接收完成了  【外部设备通过串口写入MCU】
    if(esp8266_wait_receive() == ESP8266_EOK)
    { 
        //数据发送到串口助手打印
        printf("esp8266【服务器】——>mcu: %s\r\n",esp8266_rx_buff);
        //归零
        esp8266_rx_clear();
    }
}


////从muc往esp8266[服务器]发送数据不定长数据
//void esp8266_send_data(char * fmt,...)
//{
//    va_list ap;
//    uint16_t len;
//    va_start(ap,fmt);
//    vsprintf((char*)esp8266_tx_buf, fmt, ap);
//    
//    len = strlen((const char*)esp8266_tx_buf);
//    
//    HAL_UART_Transmit(&esp8266_handle, esp8266_tx_buf, len,100);
//}


void esp8266_send_data(char *data, uint16_t len)
{
    esp8266_rx_clear();
    HAL_UART_Transmit(&esp8266_handle, (unsigned char *)data, len,100);
}


uint16_t esp8266_copy_rxdata(char *data)
{
    memcpy(data,esp8266_rx_buff,esp8266_cntPre);
    return esp8266_cntPre;
}

//测试ESP8266
uint8_t esp8266_at_test(void)
{
    return esp8266_send_command("AT\r\n","OK");
}



//esp8266工作模式
uint8_t esp8266_set_mode(uint8_t mode)
{
    switch(mode)
    {
        case ESP8266_STA_MODE:
            return esp8266_send_command("AT+CWMODE=1\r\n","OK");
        case ESP8266_AP_MODE:
            return esp8266_send_command("AT+CWMODE=2\r\n","OK");
        case ESP8266_STA_AP_MODE:
            return esp8266_send_command("AT+CWMODE=3\r\n","OK");
        default:
            return ESP8266_EINVAL;
    }
}

//入网
uint8_t esp8266_join_ap(char *ssid, char *pwd)
{
    char cmd[64];
    //将字符串连接在一起写入cmd
    sprintf(cmd,"AT+CWJAP=\"%s\",\"%s\"\r\n",ssid,pwd);
    return esp8266_send_command(cmd,"WIFI GOT IP");
}

//链接模式
uint8_t esp8266_connection_mode(uint8_t mode)
{
    char cmd[64];
    sprintf(cmd,"AT+CIPMUX=%d\r\n",mode);
    return esp8266_send_command(cmd,"OK");
}


//连接TCP服务器
uint8_t esp8266_connect_tcp_server(char *server_ip, char *server_port)
{
     char cmd[64];
    //将字符串连接在一起写入cmd    
    sprintf(cmd,"AT+CIPSTART=\"TCP\",\"%s\",%s\r\n",server_ip,server_port);
    return esp8266_send_command(cmd,"CONNECT");
}

//进入透传模式
uint8_t esp8266_enter_unvarnished(void)
{
    uint8_t ret;
    //透传模式{如果正确返回 将第一次的返回值0赋予ret}
    ret  = esp8266_send_command("AT+CIPMODE=1\r\n","OK");
    
    //发送数据{如果正确返回将第二次的返回值0赋予ret 最终ret还是0}
    ret += esp8266_send_command("AT+CIPSEND\r\n",">");
    
    
    if(ret == ESP8266_EOK)
        return ESP8266_EOK;
    else
        return ESP8266_ERROR;
    
}




void esp8266_init(uint32_t baudrate)
{
    printf("esp8266初始化开始...\r\n");
    esp8266_uart_init(baudrate);
    //eps8266的其他初始化
    printf("1、测试esp8266是否存在\r\n");
    while(esp8266_at_test())
        delay_ms(500);
    
    printf("2、设置工作模式位STA...\r\n");
    while(esp8266_set_mode(ESP8266_STA_MODE))
        delay_ms(500);
    
    printf("3、设置单路链接模式...\r\n");
    while(esp8266_connection_mode(ESP8266_SINGLE_CONNECTION))
        delay_ms(500);
    
    printf("4、连接wifi,SSID：%s,PWD：%s\r\n",WIFI_SSID,WIFI_PWD);
    while(esp8266_join_ap(WIFI_SSID,WIFI_PWD))
        delay_ms(1500);
    
    
    printf("5、连接TCP服务器,service_ip：%s,service_port：%s\r\n",TCP_SERVICE_IP,TCP_SERVICE_PORT);
    while(esp8266_connect_tcp_server(TCP_SERVICE_IP,TCP_SERVICE_PORT))
        delay_ms(500);
    
        
    printf("6、进入到透传模式...");
    while(esp8266_enter_unvarnished())
        delay_ms(500);
    
    printf("ESP8266已连接上TCP服务器，并进入透传模式！\r\n");
    printf("ESP8266初始化完成！\r\n");
}


//发送AT指令
uint8_t esp8266_send_command(char *cmd, char *res)
{
    uint8_t time_out = 250;
    esp8266_rx_clear();
    //发送AT指令
    HAL_UART_Transmit(&esp8266_handle,(uint8_t *)cmd, strlen(cmd),100);
    //等待2500ms
    while(time_out--)
    {
        if(esp8266_wait_receive() == ESP8266_EOK)
        {
            //在esp8266_rx_buff内容中是否存在于res，如果查到就返回该值如果没有就返回NULL
             if(strstr((const char*)esp8266_rx_buff,res) != NULL)
                 return ESP8266_EOK;
        }
        delay_ms(10);
    }
    return ESP8266_ERROR;
}


//void esp8266_test(void)
//{
//    esp8266_send_data("esp8266发送到服务器\r\n");
//    esp8266_receive_data();        
//}
/*
中断函数外使能即
启用串口的RXNE中断设置的就是CR1寄存器的bit[5]RXNEIE位
__HAL_UART_ENABLE_IT(huart,UART_IT_RXNE);

然后电脑端串口助手发送数据存在接收移位寄存器当攒够1字节了就转移到RDR寄存器 此处就将SR寄存器中RXNE置为1
程序就进入中断函数了

这就是接收中断
接收中断最大的好处就是：CPU 不用死等串口数据，数据到了才处理



就是当数据转移至RDR寄存器 由硬件自动置为1 
如果对RDR寄存器进行读操作就自动由硬件置为0 
也就是uint8_t receive_data = (uint8_t)(USART1->DR & 0xFF); 
这样循环操作

*/


