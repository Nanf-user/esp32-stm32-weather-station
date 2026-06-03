#pragma once

/**
 * weather_client.h — 高德天气 API 客户端
 *
 * 职责：
 *  - 调用高德天气 API 获取实时天气
 *  - JSON 解析和中文→英文翻译
 *  - 返回结构化的 WeatherData
 */

#include <Arduino.h>

/**
 * 天气数据结构体
 */
struct WeatherData {
    String  weatherCN;      // 中文天气描述（如"多云"）
    String  weatherEN;      // 英文天气描述（如"Cloudy"）
    int     temperature;    // 温度（摄氏度）
    int     humidity;       // 湿度百分比（0=无数据）
    String  reportTime;     // 高德 reporttime 原始字段
    bool    valid;          // 数据是否有效
};

/**
 * 设置查询城市。
 * @param code  高德 adcode（6 位数字字符串）
 * @param name  显示用的城市名
 */
void setCity(const String &code, const String &name);

/**
 * 获取当前城市 adcode。
 */
String getCityCode(void);

/**
 * 获取当前城市名称。
 */
String getCityName(void);

/**
 * 向高德 API 发起请求，解析并返回天气数据。
 * 需要 WiFi 已连接，否则返回 valid=false。
 */
WeatherData fetchWeather(void);
