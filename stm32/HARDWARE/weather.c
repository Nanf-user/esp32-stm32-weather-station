#include "weather.h"
#include "mylcd.h"
#include "string.h"
#include "stdio.h"
#include "stdlib.h"

// 天气数据
static WeatherData_t weatherData = {0};

// ESP32 在线检测 (每100ms递增, 收到数据时清零)
static volatile uint32_t esp32_timeout_ticks = 0;
#define ESP32_TIMEOUT_TICKS  300   // 30秒 = 300 * 100ms

// LCD 颜色定义
#define COLOR_TITLE     BLUE
#define COLOR_LABEL     GRAY
#define COLOR_VALUE     BLACK
#define COLOR_BG        WHITE
#define COLOR_TEMP_HOT  RED
#define COLOR_TEMP_COLD BLUE

// ---- JSON 解析辅助函数 ----

/**
 * @brief  从简单 JSON 中提取字符串值
 * @param  json:    JSON 字符串
 * @param  key:     键名（不带引号）
 * @param  out:     输出缓冲区
 * @param  out_len: 输出缓冲区大小
 * @return 1=成功, 0=未找到
 */
static int json_find_string(const char *json, const char *key,
                            char *out, size_t out_len)
{
    char pattern[64];
    const char *pos, *end;
    size_t len;

    snprintf(pattern, sizeof(pattern), "\"%s\":\"", key);

    pos = strstr(json, pattern);
    if (!pos) return 0;

    pos += strlen(pattern);
    end = strchr(pos, '"');
    if (!end) return 0;

    len = (size_t)(end - pos);
    if (len >= out_len) len = out_len - 1;
    memcpy(out, pos, len);
    out[len] = '\0';
    return 1;
}

/**
 * @brief  从简单 JSON 中提取整数值
 * @param  json: JSON 字符串
 * @param  key:  键名（不带引号）
 * @param  out:  输出整数指针
 * @return 1=成功, 0=未找到
 */
static int json_find_int(const char *json, const char *key, int *out)
{
    char pattern[64];
    const char *pos;

    snprintf(pattern, sizeof(pattern), "\"%s\":", key);

    pos = strstr(json, pattern);
    if (!pos) return 0;

    pos += strlen(pattern);
    *out = atoi(pos);
    return 1;
}

// ---- Public API ----

/**
 * @brief  初始化天气模块
 */
void Weather_Init(void)
{
    memset(&weatherData, 0, sizeof(WeatherData_t));
}

/**
 * @brief  解析 JSON 格式的天气数据
 *
 * 支持的格式 (来自 ESP32 的 uart_protocol):
 *   {"t":"w","city":"Nanchong","tmp":28,"wth":"Cloudy","hum":65,"time":"2026-06-03 14:30","rssi":-45}
 *
 * 也兼容旧的管道分隔格式:
 *   $CITY|TEMP|WEATHER|DATE
 *
 * @param  data: 接收到的 JSON 字符串
 * @return 1=成功, 0=失败
 */
uint8_t Weather_Parse(const char *data)
{
    int int_val;

    /* 检查数据是否为空 */
    if (!data || data[0] == '\0') {
        return 0;
    }

    /* === 新 JSON 协议 === */
    if (data[0] == '{') {
        /* 检查消息类型 */
        char msg_type[4] = {0};
        json_find_string(data, "t", msg_type, sizeof(msg_type));

        /* --- 状态消息: {"t":"s","wifi":1,"ip":"...","uptime":...} --- */
        if (strcmp(msg_type, "s") == 0) {
            if (json_find_int(data, "wifi", &int_val)) {
                weatherData.wifi_connected = (uint8_t)int_val;
            }
            if (json_find_int(data, "rssi", &int_val)) {
                weatherData.rssi = (int8_t)int_val;
            }
            json_find_string(data, "fw", weatherData.fw_version,
                             sizeof(weatherData.fw_version));
            /* 收到数据，重置超时计数器 */
            esp32_timeout_ticks = 0;
            return 2;   // 2 = 状态更新，通知主循环刷新 WiFi 行
        }

        /* --- 天气消息 --- */
        if (strcmp(msg_type, "w") != 0) {
            return 0;   // 未知消息类型
        }

        /* 城市 */
        json_find_string(data, "city", weatherData.city,
                         sizeof(weatherData.city));
        if (weatherData.city[0] == '\0') {
            /* city 是必须字段 */
            return 0;
        }

        /* 温度 */
        if (json_find_int(data, "tmp", &int_val)) {
            weatherData.temperature = (int16_t)int_val;
        }

        /* 天气状况 */
        json_find_string(data, "wth", weatherData.weather,
                         sizeof(weatherData.weather));

        /* 日期时间 */
        json_find_string(data, "time", weatherData.date,
                         sizeof(weatherData.date));

        /* 湿度 (可选) */
        if (json_find_int(data, "hum", &int_val)) {
            weatherData.humidity = (uint8_t)int_val;
        }

        /* WiFi 信号强度 (可选) */
        if (json_find_int(data, "rssi", &int_val)) {
            weatherData.rssi = (int8_t)int_val;
        }

        /* WiFi 连接状态 (可选) */
        if (json_find_int(data, "wifi", &int_val)) {
            weatherData.wifi_connected = (uint8_t)int_val;
        }

        /* 固件版本 (可选) */
        json_find_string(data, "fw", weatherData.fw_version,
                         sizeof(weatherData.fw_version));

        /* 收到数据，重置超时计数器 */
        esp32_timeout_ticks = 0;

        weatherData.valid = 1;
        return 1;
    }

    /* === 旧协议兼容: $CITY|TEMP|WEATHER|DATE === */
    if (data[0] == '$') {
        char buf[128];
        char *token;
        char *saveptr;
        char *end;

        strncpy(buf, data + 1, sizeof(buf) - 1);
        buf[sizeof(buf) - 1] = '\0';

        /* 城市 */
        token = strtok_r(buf, "|", &saveptr);
        if (token == NULL) return 0;
        strncpy(weatherData.city, token, sizeof(weatherData.city) - 1);
        weatherData.city[sizeof(weatherData.city) - 1] = '\0';

        /* 温度 */
        token = strtok_r(NULL, "|", &saveptr);
        if (token == NULL) return 0;
        weatherData.temperature = atoi(token);

        /* 天气 */
        token = strtok_r(NULL, "|", &saveptr);
        if (token == NULL) return 0;
        strncpy(weatherData.weather, token, sizeof(weatherData.weather) - 1);
        weatherData.weather[sizeof(weatherData.weather) - 1] = '\0';

        /* 日期 */
        token = strtok_r(NULL, "|", &saveptr);
        if (token == NULL) return 0;
        end = token + strlen(token) - 1;
        while (end > token && (*end == '\r' || *end == '\n')) {
            *end = '\0';
            end--;
        }
        strncpy(weatherData.date, token, sizeof(weatherData.date) - 1);
        weatherData.date[sizeof(weatherData.date) - 1] = '\0';

        weatherData.valid = 1;
        return 1;
    }

    /* 未知格式 */
    return 0;
}

/**
 * @brief  在 LCD 上显示天气数据
 */
void Weather_Display(void)
{
    char tempStr[32];
    uint16_t tempColor;

    if (!weatherData.valid) {
        Weather_ShowWaiting();
        return;
    }

    /* 清屏 */
    ST7789_Clear(COLOR_BG);

    /* 标题 */
    POINT_COLOR = COLOR_TITLE;
    LCD_ShowString(30, 10, (const u8 *)"WEATHER STATION", COLOR_TITLE, COLOR_BG, 24, 0);

    /* 分隔线 */
    LCD_ShowString(10, 45, (const u8 *)"----------------", COLOR_LABEL, COLOR_BG, 12, 0);

    /* 城市 */
    LCD_ShowString(10, 65, (const u8 *)"City:", COLOR_LABEL, COLOR_BG, 16, 0);
    LCD_ShowString(60, 65, (const u8 *)weatherData.city, COLOR_VALUE, COLOR_BG, 16, 0);

    /* 温度 (根据温度选颜色) */
    LCD_ShowString(10, 95, (const u8 *)"Temp:", COLOR_LABEL, COLOR_BG, 16, 0);
    if (weatherData.temperature >= 30) {
        tempColor = COLOR_TEMP_HOT;
    } else if (weatherData.temperature <= 10) {
        tempColor = COLOR_TEMP_COLD;
    } else {
        tempColor = COLOR_VALUE;
    }
    sprintf(tempStr, "%d  C", weatherData.temperature);
    LCD_ShowString(60, 95, (const u8 *)tempStr, tempColor, COLOR_BG, 24, 0);

    /* 天气 */
    LCD_ShowString(10, 135, (const u8 *)"Weather:", COLOR_LABEL, COLOR_BG, 16, 0);
    LCD_ShowString(100, 135, (const u8 *)weatherData.weather, COLOR_VALUE, COLOR_BG, 16, 0);

    /* 湿度 */
    if (weatherData.humidity > 0) {
        LCD_ShowString(10, 165, (const u8 *)"Humidity:", COLOR_LABEL, COLOR_BG, 16, 0);
        sprintf(tempStr, "%d %%", weatherData.humidity);
        LCD_ShowString(100, 165, (const u8 *)tempStr, COLOR_VALUE, COLOR_BG, 16, 0);
    }

    /* 日期 */
    LCD_ShowString(10, 200, (const u8 *)"Date:", COLOR_LABEL, COLOR_BG, 16, 0);
    LCD_ShowString(60, 200, (const u8 *)weatherData.date, COLOR_VALUE, COLOR_BG, 16, 0);

    /* WiFi 状态 / ESP32 在线检测 */
    {
        const char *wifi_status;
        uint16_t wifi_color;

        if (!Weather_IsEsp32Online()) {
            wifi_status = "ESP32 Offline!";
            wifi_color  = RED;
            sprintf(tempStr, "%s", wifi_status);
        } else if (weatherData.wifi_connected) {
            wifi_status = "WiFi: Connected";
            wifi_color  = GREEN;
            if (weatherData.rssi != 0) {
                sprintf(tempStr, "%s  (%d dBm)", wifi_status, weatherData.rssi);
            } else {
                sprintf(tempStr, "%s", wifi_status);
            }
        } else {
            wifi_status = "WiFi: Disconnected";
            wifi_color  = RED;
            if (weatherData.rssi != 0) {
                sprintf(tempStr, "%s  (%d dBm)", wifi_status, weatherData.rssi);
            } else {
                sprintf(tempStr, "%s", wifi_status);
            }
        }

        LCD_ShowString(10, 235, (const u8 *)tempStr, wifi_color, COLOR_BG, 12, 0);
    }

    /* 底部提示 */
    LCD_ShowString(10, 300, (const u8 *)"Update every 30min", COLOR_LABEL, COLOR_BG, 12, 0);
}

/**
 * @brief  显示等待界面（无数据时）
 */
void Weather_ShowWaiting(void)
{
    ST7789_Clear(COLOR_BG);

    POINT_COLOR = COLOR_TITLE;
    LCD_ShowString(30, 80, (const u8 *)"WEATHER STATION", COLOR_TITLE, COLOR_BG, 24, 0);

    LCD_ShowString(30, 150, (const u8 *)"Waiting for data...", COLOR_LABEL, COLOR_BG, 16, 0);
    LCD_ShowString(10, 200, (const u8 *)"Check ESP32 connection", COLOR_LABEL, COLOR_BG, 12, 0);
    LCD_ShowString(10, 220, (const u8 *)"USART2 PA2/PA3", COLOR_LABEL, COLOR_BG, 12, 0);
}

/**
 * @brief  检查数据是否有效
 */
uint8_t Weather_IsValid(void)
{
    return weatherData.valid;
}

/**
 * @brief  获取天气数据指针
 */
const WeatherData_t *Weather_GetData(void)
{
    return &weatherData;
}

/**
 * @brief  每 100ms 调用一次，递增 ESP32 超时计数器。
 *         应在主循环的 delay_ms(100) 附近调用。
 */
void Weather_UpdateTick(void)
{
    if (esp32_timeout_ticks < ESP32_TIMEOUT_TICKS + 10) {
        esp32_timeout_ticks++;
    }
}

/**
 * @brief  检查 ESP32 是否在线（最近 30 秒内收到过数据）。
 * @return 1=在线, 0=超时离线
 */
uint8_t Weather_IsEsp32Online(void)
{
    return (esp32_timeout_ticks < ESP32_TIMEOUT_TICKS) ? 1 : 0;
}
