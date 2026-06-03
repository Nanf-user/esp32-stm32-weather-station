#pragma once

/**
 * config.h — 非敏感配置常量
 *
 * 所有可公开提交的配置项放在这里。
 * WiFi 密码、API key 等敏感信息请在 secrets.h 中配置。
 */

#include <Arduino.h>

// ---- 更新间隔 ----
// 天气数据自动更新间隔（毫秒），默认 30 分钟
#define UPDATE_INTERVAL 1800000

// ---- 串口引脚 ----
// 连接 STM32 的 UART2
#define RXD2 16
#define TXD2 17

// ---- NTP 配置 ----
// 使用阿里云 NTP 服务器，东八区（UTC+8）
#define NTP_SERVER "ntp.aliyun.com"
#define GMT_OFFSET_SEC (8 * 3600)
#define DAYLIGHT_OFFSET_SEC 0
