#include "onenet.h"
#include "esp8266.h"

char MQTT_ClientID[100]; //MQTT_客户端ID   设备名称  onenet平台设备名称最大64+1['\0']
char MQTT_UserName[100]; //MQTT_用户名     产品名称  onenet平台产品id没有明确大小但一般20够用
char MQTT_PassWord[200]; //MQTT_密码       token     onenet平台计算的token最后一个等号后的值没有明确大小但一般100够用
char MQTT_ETIME [200];   //MQTT_时间戳     et        

uint8_t *mqtt_rxbuf;        //接收缓冲区的指针（地址标签），先空着运行时让它指向真正装数据的数组
uint8_t *mqtt_txbuf;        //发送缓冲区的指针（地址标签），先空着运行时指向要发出去的数据
uint16_t mqtt_rxlen;        //记录收到的数据有多少字节
uint16_t mqtt_txlen;        //记录要发送的数据有多少字节
uint8_t _mqtt_txbuf[MQTT_BUFFER_SIZE];   //发送数据缓存区，真正开辟的 512 * 1 字节发送数据仓库（注释：发送数据缓存区）
uint8_t _mqtt_rxbuf[MQTT_BUFFER_SIZE];   //接收数据缓存区，真正开辟的 512 * 1 字节接收数据仓库（注释：接收数据缓存区）


//MQTT控制报文类型【来自MQTT手册】
typedef enum
{
    /*名字*       *值*            *报文流动方向*            *描述*        */
    
    M_RESERVED1    =0,    //    禁止                    保留
    M_CONNECT        ,    //    客户端到服务端          客户端请求连接服务端
    M_CONNACK        ,    //    服务端到客户端          连接报文确认
    M_PUBLISH        ,    //    两个方向都允许          发布消息
    M_PUBACK         ,    //    两个方向都允许          QoS 1消息发布收到确认
    M_PUBREC         ,    //    两个方向都允许          发布收到（保证交付第一步）
    M_PUBREL         ,    //    两个方向都允许          发布释放（保证交付第二步）
    M_PUBCOMP        ,    //    两个方向都允许          QoS 2消息发布完成（保证交互第三步）
    M_SUBSCRIBE      ,    //    客户端到服务端          客户端订阅请求
    M_SUBACK         ,    //    服务端到客户端          订阅请求报文确认
    M_UNSUBSCRIBE    ,    //    客户端到服务端          客户端取消订阅请求
    M_UNSUBACK       ,    //    服务端到客户端          取消订阅报文确认
    M_PINGREQ        ,    //    客户端到服务端          心跳请求
    M_PINGRESP       ,    //    服务端到客户端          心跳响应
    M_DISCONNECT     ,    //    客户端到服务端          客户端断开连接
    M_RESERVED2      ,    //    禁止                    保留
}_typdef_mqtt_message;


//CONNACK报文-确认连接请求 就是连接服务器是否正常的回应，正常客户端收到20 02 00 00
const uint8_t parket_connetAck[] = {0x20,0x02,0x00,0x00};

//DISCONNECT-断开连接 客户端发0E 00给服务器就表示设备断开连接了
const uint8_t parket_disconnet[] = {0xe0,0x00};

//PINGREQ-心跳请求 设备给服务器发C0 00
const uint8_t parket_heart[] = {0xc0,0x00};

//PINGRESP-心跳响应 服务器给设备发D0 00 这块应该是不对
const uint8_t parket_heart_reply[] = {0xc0,0x00};

//SUBACK-订阅确认 设备订阅成功了服务器就返回 90 03 XX XX 其中90 03是固定报头
const uint8_t parket_subAck[] = {0x90,0x03};

/*
函数功能: 初始化阿里云物联网服务器的登录参数
*/


//密码
//加密之前的数据格式:  clientId*deviceName*productKey#
// *替换为DeviceName  #替换为ProductKey  加密密钥是DeviceSecret  加密方式是HmacSHA1  
//PassWord明文=  clientIdiot_devicedeviceNameiot_deviceproductKeya1VMIfYeEEE
//hmacsha1加密网站：http://encode.chahuo.com/
//加密的密钥：DeviceSecret

/**
  * @brief  客户端标识符(设备名称) 用户名(产品ID) Password
  * @note   以OneNet平台为例
  * @param  ProductKey: 设备的名称
  * @param  DeviceName: 产品的ID
  * @param  Etime: 过期时间戳
  * @param  DeviceSecret: 计算token最后一个等号后边的全部内容
  * @retval 无返回值
  */
void mqtt_login_init(char *ProductKey,char *DeviceName,char *Etime,char *DeviceSecret)
{
//    sprintf(MQTT_ClientID,"%s.%s|securemode=2,signmethod=hmacsha256,timestamp=1695871022945|",ProductKey,DeviceName);
//    sprintf(MQTT_UserName,"%s&%s",DeviceName,ProductKey);
//    sprintf(MQTT_PassWord,"%s","a8921500839307ec3fedbbcd8c0cbc19f133f68c831dcad41fe13d92dc90b89d");
    
    //连接字符串将最终的值存入MQTT_ClientID作为设备名称
    sprintf(MQTT_ClientID,"%s", DeviceName);
    
    //连接字符串将最终的值存入MQTT_UserName作为产品ID
    sprintf(MQTT_UserName,"%s", ProductKey);
    
    //连接字符串将最终的值存入MQTT_ETIME作为过期时间戳
    sprintf(MQTT_ETIME,"%s", Etime);
    
    //连接字符串将最终的值存入MQTT_PassWord作为密码
    sprintf(MQTT_PassWord,"version=2018-10-31&res=products%%2F%s%%2Fdevices%%2F%s&et=%s&method=sha1&sign=%s",ProductKey,DeviceName,Etime,DEVICE_SECRET);
}


/**
  * @brief  初始化mqtt
  * @note   本质上就是登录MQTT连接到设备，初始化清空接收和发送缓冲区暴力断开连接
  * @retval 无返回值
  */
void mqtt_init(void)
{
    //运行函数将准备好的客户端标识符(设备名称) 用户名(产品ID) Password存起来
    mqtt_login_init(PRODUCT_KEY,DEVICE_NAME,E_TIME,DEVICE_SECRET);
    
    //缓冲区赋值
    mqtt_rxbuf = _mqtt_rxbuf;
    mqtt_rxlen = MQTT_BUFFER_SIZE;
    mqtt_txbuf = _mqtt_txbuf;
    mqtt_txlen = MQTT_BUFFER_SIZE;
    
    ////先情况缓冲区中的数据防止有脏东西
    memset(mqtt_rxbuf,0,mqtt_rxlen);
    memset(mqtt_txbuf,0,mqtt_txlen);
    
    //无条件先主动断开，第一次断开可能因为网络模块还没有准备好而丢失
    mqtt_disconnect();
    delay_ms(100);
    //无条件先主动断开，第二次断开确保服务器绝对收到了断开指令。
    mqtt_disconnect();
    delay_ms(100);
}


/**
  * @brief  构造CONNECT报文并登录服务器
  * @note   【注意事项】这里写调用该函数前需要注意的硬件前提或状态（例如：调用前必须先使能 RCC 时钟）
  * @param  ClientID: 客户端标识符(设备名称)
  * @param  Username: 用户名(产品ID)
  * @param  Password: 计算的token
  * @retval 返回连接服务器状态
  *           @retval 0: 操作成功
  *           @retval -1: 操作失败
  */
uint8_t mqtt_connect(char *ClientID,char *Username,char *Password)
{
//    uint8_t i;
    uint8_t j;
    //获取有效载荷各个数据的长度
    int ClientIDLen = strlen(ClientID);
    int UsernameLen = strlen(Username);
    int PasswordLen = strlen(Password);
    
    //定义一个变量用于存储长度
    int DataLen;
    
    mqtt_txlen=0;
    
    
    /*
    可变报头+有效荷载  规定每个字段包含两个字节的长度标识  符合MQTT的UTF-8编码
    可变报头数据是10个字节 此处并不知具体值但查看手册知道大小是10字节
    有效荷载的数据是如下的和
        客户端标识符长度+两个字节的长度表示
        用户名长度+两个字节的长度表示
        Password长度+两个字节的长度表示
    */
    DataLen = 10 + (ClientIDLen+2) + (UsernameLen+2) + (PasswordLen+2);
    
    //固定报头
    //控制报文类型 该数组的第0位存0x10 也就是固定报头
    mqtt_txbuf[mqtt_txlen++] = 0x10;
    
    //剩余长度(不包括固定头部) 对可变报头+有效荷载的数据长度和128比较去判断最终剩余长度有多少数据存几个字节
    do
    {
        //有效荷载+可变报头的长度对128取余数用于判断第一个字节的剩余长度能不能存储下这些
        uint8_t encodedByte = DataLen % 128;
        
        //有效荷载+可变报头的长度对128取余商，决定下一个字节占几位
        DataLen = DataLen / 128;
        
        //如果取商大于0则第一位肯定是存不下得占用后边的字节
        if ( DataLen > 0 )
            /*
            用当前取余数的值和128逻辑与因为剩余长度是128进1。
            比如是余数是28，那么28和128与就是0001 1100 | 1000 0000 = 1001 1100
            其实这一步就是写剩余长度的第一个字节的值
            */
            encodedByte = encodedByte | 128;
        
        /*商的值不大于0那就是等于0，那就说明第一位可以存下完整的有效载荷+可变报头的
          直接将余数的值给当前的数组存起来也就是固定报头的第二位 作为剩余长度
        */
        mqtt_txbuf[mqtt_txlen++] = encodedByte;
    }while ( DataLen > 0 );
        
    
    
    //可变报头
    //协议名
    mqtt_txbuf[mqtt_txlen++] = 0;            // Protocol Name Length MSB    
    mqtt_txbuf[mqtt_txlen++] = 4;           // Protocol Name Length LSB    
    mqtt_txbuf[mqtt_txlen++] = 'M';            // ASCII Code for M    
    mqtt_txbuf[mqtt_txlen++] = 'Q';            // ASCII Code for Q    
    mqtt_txbuf[mqtt_txlen++] = 'T';            // ASCII Code for T    
    mqtt_txbuf[mqtt_txlen++] = 'T';            // ASCII Code for T    
    //协议级别
    mqtt_txbuf[mqtt_txlen++] = 4;                // MQTT Protocol version = 4  3.1.1版本协议固定值   
    //连接标志    
    mqtt_txbuf[mqtt_txlen++] = 0xC2;            // 只有UserNameFlag、PasswordFlag、CleanSession位1其余位0
    
    //保持连接的高位，总共保持100s的连接高位就是0
    mqtt_txbuf[mqtt_txlen++] = 0;                // Keep-alive Time Length MSB
    //保持连接的低位就是100
    mqtt_txbuf[mqtt_txlen++] = 100;            // Keep-alive Time Length LSB  100S心跳包  
    
    //有效荷载的客户端标识符
    mqtt_txbuf[mqtt_txlen++] = BYTE1(ClientIDLen);// Client ID length MSB
    mqtt_txbuf[mqtt_txlen++] = BYTE0(ClientIDLen);// Client ID length LSB
    //将客户端标识符写入数组当前的位和之前的数据穿起来
    memcpy(&mqtt_txbuf[mqtt_txlen],ClientID,ClientIDLen);
    //统计目前到客户端标识符的数据长度
    mqtt_txlen += ClientIDLen;
    
    if(UsernameLen > 0)
    {   
        mqtt_txbuf[mqtt_txlen++] = BYTE1(UsernameLen);        //username length MSB    
        mqtt_txbuf[mqtt_txlen++] = BYTE0(UsernameLen);        //username length LSB    
        memcpy(&mqtt_txbuf[mqtt_txlen],Username,UsernameLen);
        mqtt_txlen += UsernameLen;
    }
    
    if(PasswordLen > 0)
    {    
        mqtt_txbuf[mqtt_txlen++] = BYTE1(PasswordLen);        //password length MSB    
        mqtt_txbuf[mqtt_txlen++] = BYTE0(PasswordLen);        //password length LSB  
        memcpy(&mqtt_txbuf[mqtt_txlen],Password,PasswordLen);
        mqtt_txlen += PasswordLen; 
    }    
    
//    for(i=0;i<10;i++)
//    {
    //清零
        memset(mqtt_rxbuf,0,mqtt_rxlen);
    //发送CONNECT报文
        mqtt_send_data(mqtt_txbuf,mqtt_txlen);
//        for(j=0;j<10;j++)
//            printf("%c",mqtt_txbuf[j]);
        for(j=0;j<10;j++)
        {
            delay_ms(50);
            //检测esp8266有没有接收数据完成
            if (esp8266_wait_receive() == ESP8266_EOK)
                //如果接收完了 就将接收缓冲区数据复制一下 以防数据被覆盖
                esp8266_copy_rxdata((char *)mqtt_rxbuf);

            //检测CONNACK 如果和20 02 00 00 一致就说明连接成功了
            if(mqtt_rxbuf[0]==parket_connetAck[0] && mqtt_rxbuf[1]==parket_connetAck[1] && mqtt_rxbuf[2]==parket_connetAck[2]) //连接成功
            {
                return 0;//连接成功
            }
        }
//    }
    return 1;
}

/*
函数功能: MQTT订阅/取消订阅数据打包函数
函数参数:
    topic       主题   
    qos         消息等级 0:最多分发一次  1: 至少分发一次  2: 仅分发一次
    whether     订阅/取消订阅请求包 (1表示订阅,0表示取消订阅)
返回值: 0表示成功 1表示失败
*/
uint8_t mqtt_subscribe_topic(char *topic,uint8_t qos,uint8_t whether)
{    
//    uint8_t i;
    uint8_t j;
    mqtt_txlen=0;
    int topiclen = strlen(topic);
    
    int DataLen = 2 + (topiclen+2) + (whether?1:0);//可变报头的长度（2字节）加上有效载荷的长度
    //固定报头
    //控制报文类型
    if(whether)mqtt_txbuf[mqtt_txlen++] = 0x82; //消息类型和标志订阅
    else    mqtt_txbuf[mqtt_txlen++] = 0xA2;    //取消订阅

    //剩余长度
    do
    {
        uint8_t encodedByte = DataLen % 128;
        DataLen = DataLen / 128;
        // if there are more data to encode, set the top bit of this byte
        if ( DataLen > 0 )
            encodedByte = encodedByte | 128;
        mqtt_txbuf[mqtt_txlen++] = encodedByte;
    }while ( DataLen > 0 );    
    
    //可变报头
    mqtt_txbuf[mqtt_txlen++] = 0;            //消息标识符 MSB
    mqtt_txbuf[mqtt_txlen++] = 0x01;        //消息标识符 LSB
    //有效载荷
    mqtt_txbuf[mqtt_txlen++] = BYTE1(topiclen);//主题长度 MSB
    mqtt_txbuf[mqtt_txlen++] = BYTE0(topiclen);//主题长度 LSB   
    memcpy(&mqtt_txbuf[mqtt_txlen],topic,topiclen);
    mqtt_txlen += topiclen;
    
    if(whether)
    {
       mqtt_txbuf[mqtt_txlen++] = qos;//QoS级别
    }
    
//    for(i=0;i<10;i++)
//    {
        memset(mqtt_rxbuf,0,mqtt_rxlen);
        mqtt_send_data(mqtt_txbuf,mqtt_txlen);

        for(j=0;j<10;j++)
        {
            delay_ms(50);
            if (esp8266_wait_receive() == ESP8266_EOK)
                esp8266_copy_rxdata((char *)mqtt_rxbuf);

            if(mqtt_rxbuf[0]==parket_subAck[0] && mqtt_rxbuf[1]==parket_subAck[1]) //订阅成功               
            {
                return 0;//订阅成功
            }
        }
//    }
    return 1; //失败
}

//MQTT发布数据打包函数
//topic   主题 
//message 消息
//qos     消息等级 
uint8_t mqtt_publish_data(char *topic, char *message, uint8_t qos)
{  
    int topicLength = strlen(topic);    
    int messageLength = strlen(message);     
    static uint16_t id=0;
    int DataLen;
    mqtt_txlen=0;
    //有效载荷的长度这样计算：用固定报头中的剩余长度字段的值减去可变报头的长度
    //QOS为0时没有标识符
    //数据长度             主题名   报文标识符   有效载荷
    if(qos)    DataLen = (2+topicLength) + 2 + messageLength;       
    else    DataLen = (2+topicLength) + messageLength;   

    //固定报头
    //控制报文类型
    mqtt_txbuf[mqtt_txlen++] = 0x30;    // MQTT Message Type PUBLISH  

    //剩余长度
    do
    {
        uint8_t encodedByte = DataLen % 128;
        DataLen = DataLen / 128;
        // if there are more data to encode, set the top bit of this byte
        if ( DataLen > 0 )
            encodedByte = encodedByte | 128;
        mqtt_txbuf[mqtt_txlen++] = encodedByte;
    }while ( DataLen > 0 );    
    
    mqtt_txbuf[mqtt_txlen++] = BYTE1(topicLength);//主题长度MSB
    mqtt_txbuf[mqtt_txlen++] = BYTE0(topicLength);//主题长度LSB 
    memcpy(&mqtt_txbuf[mqtt_txlen],topic,topicLength);//拷贝主题
    mqtt_txlen += topicLength;
        
    //报文标识符
    if(qos)
    {
        mqtt_txbuf[mqtt_txlen++] = BYTE1(id);
        mqtt_txbuf[mqtt_txlen++] = BYTE0(id);
        id++;
    }
    memcpy(&mqtt_txbuf[mqtt_txlen],message,messageLength);
    mqtt_txlen += messageLength;

//    int i = 0;
//    for(i=0;i<mqtt_txlen;i++)
//        printf("%02X ", mqtt_txbuf[i]);
//    printf("\r\n");
    mqtt_send_data(mqtt_txbuf,mqtt_txlen);
    return mqtt_txlen;
}

uint8_t mqtt_receive_handle(uint8_t *data_received, Mqtt_RxData_Type *rx_data)
{
    uint8_t *p;
    uint8_t encodeByte = 0;
    uint32_t multiplier = 1, Remaining_len = 0;
    uint8_t QS_level = 0;
    
    p = data_received;
    memset(rx_data, 0, sizeof(Mqtt_RxData_Type));
    
    //解析接收数据
    if((*p != 0x30)&&(*p != 0x32)&&(*p != 0x34))   //不是发布报文头
        return 1;
    
    if(*p != 0x30) QS_level = 1;    //标记qs等级不为0
    
    p++;
    //提取剩余数据长度
    do{
        encodeByte = *p++;
        Remaining_len += (encodeByte & 0x7F) * multiplier;
        multiplier *= 128;
        
        if(multiplier > 128*128*128) //超出剩余长度最大4个字节的要求,错误
            return 2;
    }while((encodeByte & 0x80) != 0);
    
    //提取主题数据长度
    rx_data->topic_len = *p++;
    rx_data->topic_len = rx_data->topic_len * 256 + *p++;
    //提取主题
    memcpy(rx_data->topic,p,rx_data->topic_len);
    p += rx_data->topic_len;
    
    if(QS_level != 0)  //跳过报文标识符
        p += 2;
    
    //提取payload
    rx_data->payload_len = Remaining_len - rx_data->topic_len - 2;
    memcpy(rx_data->payload, p, rx_data->payload_len);
    
//    printf("topic: %s\r\n", rx_data->topic);
//    printf("topic_len: %d\r\n", rx_data->topic_len);
//    printf("payload: %s\r\n", rx_data->payload);
//    printf("payload_len: %d\r\n", rx_data->payload_len);

    return 0;
}

void mqtt_send_response(uint8_t *id)
{
    char buf[128] = {0};
    sprintf(buf,"{\"id\":\"%s\",\"code\":200,\"msg\":\"success\"}",id);
    
    mqtt_publish_data(RELY_PUBLISH_TOPIC,(char *)buf,0);
    
    printf("\r\n发布数据:\r\n");
    printf((const char *)buf);    //发布的数据打印出来
    printf("\r\n");
}

void mqtt_send_heart(void)
{
    mqtt_send_data((uint8_t *)parket_heart,sizeof(parket_heart));
}

void mqtt_disconnect(void)
{
    mqtt_send_data((uint8_t *)parket_disconnet,sizeof(parket_disconnet));
}

void mqtt_send_data(uint8_t *buf,uint16_t len)
{
    esp8266_send_data((char *)buf, len);
}
