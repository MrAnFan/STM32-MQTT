# cJSON 嵌入式开发实用手册（STM32 版）

> **适用版本**：cJSON v1.7.18+（MIT License）
> **适用场景**：STM32 + ESP8266（AT 指令）+ 高德地图 API
> **核心特性**：零依赖、C89 标准、支持内存钩子
> **官方仓库**：https://github.com/DaveGamble/cJSON （唯一官方维护源）

本手册可直接放入项目仓库 `docs/` 目录作为案头参考，所有示例均为 STM32 可编译形态，注释采用 Doxygen 风格。

---

## 1. 核心数据结构与内存模型

在嵌入式系统中，理解 cJSON 的内存布局至关重要。它使用 **双向链表** 存储同级元素，使用 **树状结构** 存储嵌套数据。整个库仅由 `cJSON.c` 与 `cJSON.h` 两个文件构成，无第三方依赖。

### 1.1 节点结构体（`cJSON`）

```c
/**
 * @brief cJSON 核心节点结构（双向链表 + 树）
 * @note  请勿直接修改结构体内部成员，必须通过 API 操作
 *        type 为位标志，禁止使用 == 直接比较，请用 cJSON_IsXxx() 判断
 */
typedef struct cJSON {
    struct cJSON *next;      /* 指向同级下一个兄弟节点 (Sibling)，无则为 NULL */
    struct cJSON *prev;      /* 指向同级上一个兄弟节点 */
    struct cJSON *child;     /* 指向子节点的首个元素 (Child)，空容器为 NULL */
    int    type;             /* 节点类型位标志 (cJSON_String, cJSON_Number 等) */
    char  *valuestring;      /* 字符串值 (仅当 type 为 String 时有效) */
    int    valueint;         /* 整数值 (已废弃，建议使用 valuedouble) */
    double valuedouble;      /* 双精度浮点值 (Number 类型有效) */
    char  *string;           /* 键名 (Key)，仅当节点作为 Object 成员时有效 */
} cJSON;
```

**类型常量**：
`cJSON_Invalid` / `cJSON_NULL` / `cJSON_False` / `cJSON_True` / `cJSON_Number` / `cJSON_String` / `cJSON_Array` / `cJSON_Object` / `cJSON_Raw`

### 1.2 内存管理策略（STM32 关键）

STM32 的堆空间通常有限，默认 `malloc` 容易导致碎片化。建议通过 `cJSON_InitHooks` 重定向内存分配。

```c
/* 定义一个静态内存池 (示例：8KB，路径规划类接口建议 >= 8KB) */
#define CJSON_POOL_SIZE  8192
static uint8_t s_cjson_pool[CJSON_POOL_SIZE];
static size_t  s_pool_used = 0;

/**
 * @brief 自定义内存分配函数 (简单池分配)
 * @note  仅适用于解析完立即释放的场景，不支持碎片回收
 */
void* my_malloc(size_t size)
{
    size = (size + 7) & (~7);          /* 8 字节对齐 */
    if (s_pool_used + size > CJSON_POOL_SIZE) {
        return NULL;                    /* 内存池耗尽，Parse 将返回 NULL */
    }
    void *ptr = &s_cjson_pool[s_pool_used];
    s_pool_used += size;
    return ptr;
}

/**
 * @brief 自定义释放函数
 * @note  简化版实现：不单独释放，依赖整体重置；
 *        实际复杂项目建议改用 FreeRTOS heap_4 或 RT-Thread memheap
 */
void my_free(void *ptr)
{
    (void)ptr; /* 简化池：此处演示钩子挂载 */
}

/**
 * @brief 初始化 cJSON 内存钩子
 * @note  必须在调用任何 cJSON 函数前执行，且全生命周期仅调用一次
 */
void cJSON_Memory_Init(void)
{
    cJSON_Hooks hooks;
    hooks.malloc_fn = my_malloc;
    hooks.free_fn   = my_free;
    cJSON_InitHooks(&hooks);

    s_pool_used = 0; /* 重置池指针 */
}
```

---

## 2. API 速查表

### 2.1 解析（字符串 → 树）

| 函数 | 说明 | 注意事项 |
| :--- | :--- | :--- |
| `cJSON *cJSON_Parse(const char *value)` | 解析 `\0` 结尾的 JSON 字符串，失败返回 NULL | 字符串必须以 `\0` 结尾 |
| `cJSON *cJSON_ParseWithLength(const char *value, size_t len)` | 解析不定长缓冲区 | **推荐**，防止串口缓冲区未补零导致错误 |
| `cJSON *cJSON_ParseWithOpts(const char *value, const char **end, cJSON_bool null_term)` | 可获取解析结束位置 | 多线程场景 |
| `const char *cJSON_GetErrorPtr(void)` | 获取解析出错位置指针 | 用全局变量，多线程禁用 |
| `void cJSON_Delete(cJSON *item)` | 递归释放整棵树 | **必须调用**，否则内存泄漏 |

### 2.2 取值（按路径访问）

| 函数 | 说明 |
| :--- | :--- |
| `cJSON_GetObjectItemCaseSensitive(obj, "key")` | 取对象成员（大小写敏感，符合 JSON 标准，**推荐**） |
| `cJSON_GetObjectItem(obj, "key")` | 大小写不敏感（已废弃，勿用） |
| `cJSON_GetArrayItem(arr, index)` | 取数组元素，index 从 0 开始 |
| `cJSON_GetArraySize(arr)` | 取数组/对象元素个数 |
| `cJSON_GetStringValue(item)` | 安全取字符串，非字符串返回 NULL |
| `cJSON_GetNumberValue(item)` | 安全取数值，非数值返回 NaN（`cJSON_DisableFloat` 后不可用） |

**类型判断**（均内置 NULL 检查，可直接用于 if 条件）：
`cJSON_IsString` / `cJSON_IsNumber` / `cJSON_IsArray` / `cJSON_IsObject` / `cJSON_IsBool` / `cJSON_IsTrue` / `cJSON_IsFalse` / `cJSON_IsNull`

**遍历宏**：

```c
cJSON *elem = NULL;
cJSON_ArrayForEach(elem, array) {
    /* elem 依次指向每个元素，O(n)，优于按下标循环的 O(n^2) */
}
```

### 2.3 构造（程序 → JSON）

| 创建函数 | 说明 |
| :--- | :--- |
| `cJSON_CreateObject()` | 创建空对象 `{}` |
| `cJSON_CreateArray()` | 创建空数组 `[]` |
| `cJSON_CreateString(const char *s)` | 创建字符串节点 |
| `cJSON_CreateNumber(double n)` | 创建数值节点 |
| `cJSON_CreateBool(cJSON_bool b)` | 创建布尔节点 |
| `cJSON_CreateNull()` | 创建 null 节点 |

| 添加函数 | 说明 |
| :--- | :--- |
| `cJSON_AddItemToObject(obj, "key", item)` | 添加键值对，**所有权转移给 obj** |
| `cJSON_AddItemToArray(arr, item)` | 追加到数组，**所有权转移给 arr** |
| `cJSON_AddStringToObject(obj, "key", s)` | 创建 + 添加一步完成 |
| `cJSON_AddNumberToObject(obj, "key", n)` | 同上 |

| 移除函数 | 说明 |
| :--- | :--- |
| `cJSON_DetachItemViaPointer(parent, item)` | 从父节点摘除（不释放，所有权归还调用方） |
| `cJSON_DeleteItemFromObject(obj, "key")` | 按键名删除并释放 |
| `cJSON_DeleteItemFromArray(arr, which)` | 按下标删除并释放 |

### 2.4 序列化（树 → 字符串）

| 函数 | 说明 | 注意事项 |
| :--- | :--- | :--- |
| `cJSON_Print(item)` | 带缩进格式化输出 | 返回堆内存，**必须 free**，体积约为紧凑 2~3 倍 |
| `cJSON_PrintUnformatted(item)` | 紧凑输出 | 返回堆内存，**必须 free**，上报数据首选 |
| `cJSON_PrintBuffered(item, prebuffer, fmt)` | 指定初始缓冲，减少 realloc | 返回堆内存，**必须 free** |
| `cJSON_PrintPreallocated(item, buf, len, fmt)` | 输出到已有缓冲区，**零动态分配** | STM32 首选，自动补 `\0` |

---

## 3. 常用 API 示例

### 3.1 解析 JSON（HTTP 响应处理）

**场景**：解析 ESP8266 接收到的 HTTP 响应体。

```c
#include "cJSON.h"
#include <stdio.h>
#include <string.h>

/**
 * @brief 解析高德地图 Geocoding 响应，提取经纬度
 * @param json_str HTTP 响应体字符串
 * @param out_lon  输出经度缓冲区（建议 >= 16 字节）
 * @param out_lat  输出纬度缓冲区（建议 >= 16 字节）
 * @retval 0: 成功, -1: 解析失败, -2: 状态码异常, -3: 字段缺失
 * @note  内部所有节点由 root 统一管理，仅需一次 cJSON_Delete
 */
int Amap_ParseGeoResponse(const char *json_str, char *out_lon, char *out_lat)
{
    cJSON *root     = NULL;
    cJSON *status   = NULL;
    cJSON *geocodes = NULL;
    cJSON *location = NULL;

    /* 1. 解析 JSON */
    root = cJSON_Parse(json_str);
    if (root == NULL) {
        const char *error_ptr = cJSON_GetErrorPtr();
        if (error_ptr != NULL) {
            printf("[CJSON] parse err near: %.32s\r\n", error_ptr);
        }
        return -1;
    }

    /* 2. 检查状态码 status == "1" */
    status = cJSON_GetObjectItemCaseSensitive(root, "status");
    if (!cJSON_IsString(status) || (strcmp(status->valuestring, "1") != 0)) {
        cJSON_Delete(root);
        return -2;
    }

    /* 3. 提取 geocodes[0].location，结构 { "geocodes": [ { "location": "108.94,34.34" } ] } */
    geocodes = cJSON_GetObjectItemCaseSensitive(root, "geocodes");
    if (cJSON_IsArray(geocodes)) {
        cJSON *first_item = cJSON_GetArrayItem(geocodes, 0);
        location = cJSON_GetObjectItemCaseSensitive(first_item, "location");

        if (cJSON_IsString(location)) {
            /* 字符串分割处理 "lon,lat"，限制宽度防溢出 */
            sscanf(location->valuestring, "%15[^,],%15s", out_lon, out_lat);
            cJSON_Delete(root);
            return 0;
        }
    }

    cJSON_Delete(root); /* 必须释放 */
    return -3;
}
```

**进阶：解析骑行路径规划，提取坐标点与红绿灯数量**

```c
/**
 * @brief 解析高德骑行路径规划响应，提取路径坐标与红绿灯总数
 * @param json_str    完整 JSON 文本
 * @param out_points  输出坐标数组，每元素格式 "lon,lat"
 * @param max_points  out_points 可容纳的最大元素数
 * @param out_light   输出红绿灯总数
 * @retval >=0: 实际提取的坐标点数, -1: 解析失败, -2: 状态码异常
 * @note  统一使用 goto cleanup 出口，保证任何分支都执行 cJSON_Delete
 */
int Amap_ParseBicycling(const char *json_str, char out_points[][32],
                        int max_points, int *out_light)
{
    int cnt = 0;
    cJSON *root = NULL, *status = NULL, *route = NULL;
    cJSON *paths = NULL, *path0 = NULL, *steps = NULL, *step = NULL;
    cJSON *polyline = NULL, *traffic = NULL;

    root = cJSON_Parse(json_str);
    if (root == NULL) return -1;

    /* 1. 校验 status == "1" */
    status = cJSON_GetObjectItemCaseSensitive(root, "status");
    if (!cJSON_IsString(status) || status->valuestring[0] != '1') {
        goto cleanup;
    }

    /* 2. 逐层定位 route.paths[0].steps */
    route = cJSON_GetObjectItemCaseSensitive(root, "route");
    paths = cJSON_GetObjectItemCaseSensitive(route, "paths");
    path0 = cJSON_GetArrayItem(paths, 0);
    steps = cJSON_GetObjectItemCaseSensitive(path0, "steps");
    if (!cJSON_IsArray(steps)) goto cleanup;

    /* 3. 遍历每个 step，提取 polyline 与红绿灯数 */
    cJSON_ArrayForEach(step, steps) {
        /* polyline 为 "lon1,lat1;lon2,lat2;..." */
        polyline = cJSON_GetObjectItemCaseSensitive(step, "polyline");
        if (cJSON_IsString(polyline) && cnt < max_points) {
            strncpy(out_points[cnt], polyline->valuestring, 31);
            out_points[cnt][31] = '\0';
            cnt++;
        }
        /* traffic_lights 为数字类型 */
        traffic = cJSON_GetObjectItemCaseSensitive(step, "traffic_lights");
        if (cJSON_IsNumber(traffic) && out_light != NULL) {
            *out_light += (int)traffic->valuedouble;
        }
    }

    cJSON_Delete(root);
    return cnt;

cleanup:
    cJSON_Delete(root); /* 唯一释放出口，防泄漏 */
    return (root == NULL) ? -1 : -2;
}
```

### 3.2 构造 JSON（数据上报）

**场景**：构造骑行轨迹数据上报给服务器。

```c
/**
 * @brief 构造骑行轨迹上报 JSON 报文
 * @param lat       纬度字符串（如 "34.341568"）
 * @param lon       经度字符串（如 "108.940174"）
 * @param speed_kmh 当前速度，单位 km/h
 * @param ts        Unix 时间戳
 * @param buf       输出缓冲区（调用者分配）
 * @param buf_len   缓冲区长度
 * @retval >0: 写入字节数, -1: 构造失败, -2: 缓冲区不足
 * @note  使用 PrintPreallocated 实现零动态分配，适配小堆 MCU
 */
int Track_BuildUploadJson(const char *lat, const char *lon, float speed_kmh,
                          uint32_t ts, char *buf, int buf_len)
{
    int ret = -1;
    cJSON *root = NULL, *pos = NULL;

    root = cJSON_CreateObject();
    if (root == NULL) return -1;

    /* 嵌套位置对象 { "pos": { "lat": "...", "lon": "..." } } */
    pos = cJSON_CreateObject();
    if (pos == NULL) goto cleanup;
    cJSON_AddStringToObject(pos, "lat", lat);
    cJSON_AddStringToObject(pos, "lon", lon);
    cJSON_AddItemToObject(root, "pos", pos); /* 所有权转移给 root */

    cJSON_AddNumberToObject(root, "speed", speed_kmh);
    cJSON_AddNumberToObject(root, "ts", (double)ts);
    cJSON_AddBoolToObject(root, "sync", 1);

    /* 紧凑输出到调用方缓冲区，fmt=false 去除缩进与换行 */
    if (!cJSON_PrintPreallocated(root, buf, buf_len, 0)) {
        ret = -2;
        goto cleanup;
    }
    ret = (int)strlen(buf);

cleanup:
    cJSON_Delete(root); /* pos 已挂入 root，随 root 一并释放 */
    return ret;
}
```

> **对照说明**：若使用 `cJSON_PrintUnformatted` 则返回堆内存，需在用完 `free()`；而 `cJSON_PrintPreallocated` 写入已有缓冲区、零动态分配，STM32 上报场景首选。

### 3.3 调试打印

```c
/**
 * @brief 将节点树输出到串口用于调试
 * @param item 待打印节点
 * @param fmt  非 0 格式化输出，0 紧凑输出
 * @note  内部 Print 系列返回的堆内存必须在函数内 free
 */
void cJSON_DumpToUart(const cJSON *item, cJSON_bool fmt)
{
    char *out = fmt ? cJSON_Print(item) : cJSON_PrintUnformatted(item);
    if (out == NULL) {
        printf("[CJSON] print failed (OOM)\r\n");
        return;
    }
    printf("%s\r\n", out);
    free(out); /* Print 系列返回值必须 free */
}
```

---

## 4. 完整调用流程（ESP8266 AT 指令 + cJSON）

主流程：AT 建立 SSL 连接 → 发送 HTTP GET → 接收响应体 → 缓冲区补零 → cJSON 解析 → 提取字段 → 释放内存。

```c
/**
 * @brief 高德 API 请求-解析主流程
 * @param url_path 请求路径（含 key 与参数，如 "/v3/geocode/geo?key=xxx&address=西安"）
 * @retval 0: 成功，其他: 错误码
 * @note  ESP8266_SendAT() / ESP8266_SendGET() / ESP8266_RecvUntilEnd()
 *        为底层串口收发封装，按实际驱动替换
 */
int Amap_RequestAndParse(const char *url_path)
{
    static char rx_buf[4096];
    int rx_len = 0;
    char lon[16], lat[16];

    /* 步骤 1：ESP8266 建立 SSL 连接（443 端口） */
    ESP8266_SendAT("AT+CIPSTART=\"SSL\",\"restapi.amap.com\",443\r\n", 3000);

    /* 步骤 2：发送 HTTP GET 请求报文（内部拼请求行 / Host / 空行） */
    ESP8266_SendGET(url_path, "restapi.amap.com");

    /* 步骤 3：循环接收响应体直到结束（此处以阻塞收取为例） */
    rx_len = ESP8266_RecvUntilEnd(rx_buf, sizeof(rx_buf) - 1, 5000);
    if (rx_len <= 0) return -10;
    rx_buf[rx_len] = '\0';   /* 关键：手动补 '\0'，否则解析越界 */

    /* 步骤 4：跳过 HTTP 响应头，定位到第一个 '{' 即为 JSON 体起点 */
    char *json_body = strchr(rx_buf, '{');
    if (json_body == NULL) return -11;

    /* 步骤 5：调用 cJSON 解析并提取字段 */
    if (Amap_ParseGeoResponse(json_body, lon, lat) != 0) {
        return -12;
    }

    /* 步骤 6：断开连接，交业务层使用 lon / lat */
    ESP8266_SendAT("AT+CIPCLOSE\r\n", 500);
    printf("[AMAP] lon=%s lat=%s\r\n", lon, lat);
    return 0;
}
```

**流程图（文字版）**：

```
开始
 └─ ESP8266 接收 HTTP 数据
     └─ 数据接收完整？ ── 否 ──┐（继续接收）
            │是                 ┘
            ▼
     缓冲区补 '\0'
            ▼
     cJSON_Parse 解析 ── 失败 ─→ 打印错误日志(GetErrorPtr) ─┐
            │成功                                            │
            ▼                                                │
     遍历 / 提取所需字段                                      │
            ▼                                                ▼
     cJSON_Delete 释放内存  <--------------------------------
            ▼
     业务逻辑处理（导航 / 显示）
```

---

## 5. 避坑指南（STM32 特有）

| 问题 | 对策 |
| :--- | :--- |
| 堆空间不足导致 Parse 返回 NULL | 调大 Keil `Heap_Size`，或使用第 1.2 节内存池钩子 |
| 串口缓冲区未 `\0` 结尾 | 接收完成后补 `rx_buf[len]='\0'`，或改用 `cJSON_ParseWithLength` |
| 浮点解析占用大量 Flash（无 FPU 如 F103） | 在 `cJSON.h` 顶部定义 `#define cJSON_DisableFloat`，经纬度按字符串处理 |
| 忘记 `cJSON_Delete` 导致内存泄漏 | 每个 Parse 对应一个 Delete，统一用 `goto cleanup` 出口 |
| 子节点被重复释放（双重 free） | 已 `Add` 进父节点的子项 **禁止** 再单独 `cJSON_Delete` |
| `Print` 系列返回的字符串未释放 | `cJSON_Print` / `PrintUnformatted` / `PrintBuffered` 返回值必须 `free()` |
| 多线程同时调用 | cJSON 默认非线程安全；加互斥锁或每任务独立解析，且禁用 `GetErrorPtr` |
| 嵌套过深栈溢出 | `cJSON_Delete` 递归调用；高德响应层级浅（<10 层）一般安全，未知来源数据需警惕 |
| 大小写不一致取不到字段 | 使用 `cJSON_GetObjectItemCaseSensitive`，高德返回 Key 固定，敏感版更快更安全 |

---

## 6. 官方约束（Caveats）

- 仅支持 UTF-8 编码，不支持字符串内嵌 `\0`
- 严格遵循 ANSI C（C89），**不可用 C++ 编译器编译**
- 浮点仅正式支持 IEEE754 double，浮点字面量最长 63 字符
- 嵌套深度默认限制 1000 层（`CJSON_NESTING_LIMIT`），防栈溢出
- 默认非线程安全，除非不用 `cJSON_GetErrorPtr` 且 `cJSON_InitHooks` 只在线程启动前调用

---

## 7. Keil 工程集成步骤

1. 从官方仓库下载 `cJSON.c`、`cJSON.h`，拷入工程 `Middlewares/cJSON/` 目录。
2. Keil 中将 `cJSON.c` 加入源文件分组，Include Path 添加该目录。
3. 在 `main.c` 初始化阶段调用 `cJSON_Memory_Init()`（若使用内存池钩子）。
4. 若目标芯片无 FPU，在 `cJSON.h` 顶部加 `#define cJSON_DisableFloat`。
5. 编译报错栈/堆不足时，在启动文件 `startup_stm32xxxx.s` 中调大 `Heap_Size`（如 `0x2000`）。
6. 建议将本手册（`.md`）一并放入仓库 `docs/` 目录，纳入 Git 版本管理。

---

*本手册依据 cJSON 官方 README.md 与 cJSON.h 头文件注释整理，针对 STM32 + ESP8266 骑行码表项目裁剪优化。*
