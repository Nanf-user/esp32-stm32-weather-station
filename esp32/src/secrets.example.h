#pragma once

/**
 * secrets.example.h — 敏感凭据模板
 *
 * 使用方法：
 *   1. 复制此文件为 secrets.h
 *   2. 填入你的 WiFi 密码和高德 API Key
 *   3. secrets.h 已在 .gitignore 中，不会被提交到 git
 */

// WiFi 网络
#define WIFI_SSID "YourWiFiSSID"
#define WIFI_PASSWORD "YourWiFiPassword"

// 高德地图 Web API Key
// 申请地址: https://console.amap.com/dev/key/app
#define AMAP_API_KEY "your_amap_api_key_here"
