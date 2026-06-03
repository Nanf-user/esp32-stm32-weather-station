#pragma once

/**
 * wifi_manager.h — WiFi 连接管理
 *
 * 职责：
 *  - WiFi 初始化和连接
 *  - 事件驱动的状态跟踪（WiFi.onEvent）
 *  - 非阻塞重连
 *  - 提供连接状态、IP、信号强度查询
 */

#include <Arduino.h>
#include <WiFi.h>

/**
 * 初始化 WiFi 并阻塞等待连接。
 * 最多重试 40 次，每次 500ms（最长 20 秒）。
 * 注册 WiFi 事件回调以跟踪断开/重连。
 */
void initWiFi(void);

/**
 * 检查 WiFi 是否已连接。
 */
bool isWiFiConnected(void);

/**
 * 获取本地 IP 地址字符串。
 */
String getWiFiIP(void);

/**
 * 获取 WiFi 信号强度 (dBm)。
 * 未连接时返回 0。
 */
int getWiFiRSSI(void);

/**
 * 非阻塞 WiFi 维护：检测断线并尝试重连。
 * 应在 loop() 中定期调用。
 */
void handleWiFi(void);

/**
 * 获取 WiFi SSID 字符串
 */
String getWiFiSSID(void);
