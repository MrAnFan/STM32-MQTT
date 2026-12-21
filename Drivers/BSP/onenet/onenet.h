#ifndef _ONENET_H_
#define _ONENET_H_

#include "string.h"
#include "stdio.h"
#include "stdlib.h"
#include "stdarg.h"
#include "delay.h"


/*
获取字节中的第一二三四个字节内容执行顺序如下
1.&dwTemp获取dwTemp对象在内存中的地址
2.( char *)(&dwTemp)将dwTemp对象在内存中的地址强转为8个字节的地址 并没有改变值
3.*解引用获取最终地址的值  不管数据多长每次都是一次取8位 然后再取下一个8位
*/
#define BYTE0(dwTemp)       (*( char *)(&dwTemp))    
#define BYTE1(dwTemp)       (*((char *)(&dwTemp) + 1))
#define BYTE2(dwTemp)       (*((char *)(&dwTemp) + 2))
#define BYTE3(dwTemp)       (*((char *)(&dwTemp) + 3))
    
extern char MQTT_ClientID[100]; //MQTT_客户端ID
extern char MQTT_UserName[100]; //MQTT_用户名
extern char MQTT_PassWord[200]; //MQTT_密码

#define MQTT_BUFFER_SIZE    512
#define SUBSCRIBE_CODE_LSB      0x01        //订阅报文可变报头的报文标识码的LSB，MSB为0即可

typedef struct
{
    uint8_t topic[512];
    uint16_t topic_len;
    uint8_t payload[512];
    uint16_t payload_len;
} Mqtt_RxData_Type;

//云服务器的设备证书 
#define PRODUCT_KEY "3CFFzr54gM"                            //产品UD
#define DEVICE_NAME "dht11_01"                              //设备名称
#define DEVICE_SECRET "rZuCsER5XUaFIlZr6wF4P%2Fn0jKE%3D"    //token【最后一个等号后边的值】
#define E_TIME "4953105579"                                 //过期时间戳

//订阅与发布的主题
#define RELY_PUBLISH_TOPIC  "$sys/3CFFzr54gM/dht11_01/thing/property/set_reply"  //属性设置应答订阅主题,onenet studio定义好的
#define SET_TOPIC  "$sys/3CFFzr54gM/dht11_01/thing/property/set"
#define POST_TOPIC "$sys/3CFFzr54gM/dht11_01/thing/property/post"
//事件上报主题
#define EVENT_PUBLISH_TOPIC   "$sys/3CFFzr54gM/dht11_01/thing/event/post"  //发布主题,onenet studio定义好的

//阿里云用户名初始化
void mqtt_login_init(char *ProductKey,char *DeviceName,char *Etime,char *DeviceSecret);


//MQTT协议相关函数声明
uint8_t mqtt_publish_data(char *topic, char *message, uint8_t qos);    //发布数据
uint8_t mqtt_subscribe_topic(char *topic,uint8_t qos,uint8_t whether); //订阅主题
void mqtt_init(void);                                                  //初始化
uint8_t mqtt_connect(char *ClientID,char *Username,char *Password);    //Connect报文连接
void mqtt_send_heart(void);                                            //心跳包
void mqtt_disconnect(void);                                            //取消连接
void mqtt_send_data(uint8_t *buf,uint16_t len);                        //利用esp8266发送数据[publish报文中的有效载荷]
void mqtt_send_response(uint8_t *id);
uint8_t mqtt_receive_handle(uint8_t *data_received, Mqtt_RxData_Type *rx_data);    //接收服务器发送来的数据
#endif
