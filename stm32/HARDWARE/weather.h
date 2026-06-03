#ifndef __WEATHER_H
#define __WEATHER_H

#include "stm32f4xx.h"

// 天气数据结构
typedef struct {
    char city[32];        // 城市名
    int16_t temperature;  // 温度 (摄氏度)
    char weather[32];     // 天气状况 (英文)
    char date[20];        // 日期时间 YYYY-MM-DD HH:MM
    uint8_t humidity;     // 湿度百分比 (0=无数据)
    int8_t  rssi;         // ESP32 WiFi 信号强度 (dBm, 0=无数据)
    uint8_t wifi_connected; // WiFi 连接状态 (1=已连接, 0=未连接)
    char fw_version[16];  // ESP32 固件版本
    uint8_t valid;        // 数据有效标志 (1=有效)
} WeatherData_t;

// 函数声明
void Weather_Init(void);
uint8_t Weather_Parse(const char *data);
void Weather_Display(void);
void Weather_ShowWaiting(void);
uint8_t Weather_IsValid(void);
const WeatherData_t *Weather_GetData(void);

// 实时状态追踪（每 100ms 调用一次）
void Weather_UpdateTick(void);
uint8_t Weather_IsEsp32Online(void);

#endif
