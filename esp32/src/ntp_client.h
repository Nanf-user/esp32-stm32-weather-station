#pragma once

/**
 * ntp_client.h — NTP 时间同步
 *
 * 职责：
 *  - 配置 NTP 服务器和时区
 *  - 获取格式化的当前时间字符串
 */

#include <Arduino.h>

/**
 * 初始化 NTP 客户端。
 * 需在 WiFi 连接后调用。
 * @param timeout_ms  同步超时（毫秒），默认 5000ms
 * @return  true=同步成功，false=超时失败
 */
bool initNTP(unsigned long timeout_ms = 5000);

/**
 * 获取格式化的当前时间字符串。
 * 格式：YYYY-MM-DD HH:MM
 * @param buf      输出缓冲区
 * @param bufSize  缓冲区大小（至少 20 字节）
 * @return  true=成功，false=NTP 尚未同步
 */
bool getTimeStr(char *buf, size_t bufSize);

/**
 * 获取 struct tm 格式的当前时间。
 * @return  true=成功
 */
bool getCurrentTime(struct tm &out);
