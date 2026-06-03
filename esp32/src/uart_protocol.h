#pragma once

/**
 * uart_protocol.h — 与 STM32 的串口通信协议
 *
 * 使用自定义 JSON 格式：
 *
 * ESP32 → STM32（天气数据）:
 *   {"t":"w","city":"Nanchong","tmp":28,"wth":"Cloudy","hum":65,"time":"2026-06-03 14:30","rssi":-45}
 *
 * ESP32 → STM32（状态信息）:
 *   {"t":"s","wifi":1,"ip":"192.168.1.100","uptime":3600,"fw":"1.0.0"}
 *
 * STM32 → ESP32（命令）:
 *   {"cmd":"fetch"}
 */

#include <Arduino.h>
#include "weather_client.h"

/**
 * 初始化串口（Serial2, 9600 8N1）。
 */
void uartProtocolInit(void);

/**
 * 发送天气数据包到 STM32（JSON 格式）。
 * @param data          天气数据
 * @param rssi          WiFi 信号强度 (dBm)
 * @param wifiConnected WiFi 是否已连接
 */
void sendWeatherPacket(const WeatherData &data, int rssi, bool wifiConnected);

/**
 * 发送状态信息包到 STM32。
 */
void sendStatusPacket(bool wifiConnected, const String &ip,
                      unsigned long uptimeSec, const String &fwVersion);

/**
 * 读取 STM32 发来的命令（非阻塞）。
 * @return 命令字符串，无数据时返回空字符串。
 */
String readCommand(void);
