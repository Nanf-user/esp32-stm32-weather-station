#include <Arduino.h>
#include "config.h"
#include "wifi_manager.h"
#include "weather_client.h"
#include "ntp_client.h"
#include "uart_protocol.h"

// ---- 全局状态 ----
static unsigned long lastUpdate   = 0;
static bool          hasData      = false;
static bool          ntpReady     = false;
static const char   *FW_VERSION   = "1.0.0";

// ---- Setup ----
void setup()
{
    // 调试串口
    Serial.begin(115200);
    delay(100);
    Serial.println("\n=== ESP32 Weather Bridge v" + String(FW_VERSION) + " ===");

    // 初始化与 STM32 的通信串口
    uartProtocolInit();

    // WiFi 连接
    initWiFi();

    if (isWiFiConnected()) {
        // NTP 时间同步
        ntpReady = initNTP(5000);

        // 首次获取天气
        WeatherData wd = fetchWeather();
        if (wd.valid) {
            // 用 NTP 时间替换 reporttime
            char timeBuf[20];
            if (getTimeStr(timeBuf, sizeof(timeBuf))) {
                wd.reportTime = String(timeBuf);
            }
            sendWeatherPacket(wd, getWiFiRSSI(), isWiFiConnected());
            hasData = true;
        }
    }

    lastUpdate = millis();
}

// ---- Loop ----
void loop()
{
    unsigned long now = millis();

    // 1. 检查 STM32 是否发来命令
    String cmd = readCommand();
    if (cmd.length() > 0) {
        // 支持旧协议 "$FETCH" 和新 JSON 协议 "{"cmd":"fetch"}"
        if (cmd == "$FETCH" || cmd.indexOf("\"fetch\"") >= 0) {
            Serial.println("[Cmd] FETCH requested");
            WeatherData wd = fetchWeather();
            if (wd.valid) {
                char timeBuf[20];
                if (getTimeStr(timeBuf, sizeof(timeBuf))) {
                    wd.reportTime = String(timeBuf);
                } else if (wd.reportTime.length() >= 16) {
                    // 使用高德 reporttime 作为回退
                }
                sendWeatherPacket(wd, getWiFiRSSI(), isWiFiConnected());
                hasData = true;
            }
            lastUpdate = now;
        }
    }

    // 2. 定时自动更新（每 30 分钟）
    if (now - lastUpdate >= UPDATE_INTERVAL || !hasData) {
        WeatherData wd = fetchWeather();
        if (wd.valid) {
            char timeBuf[20];
            if (getTimeStr(timeBuf, sizeof(timeBuf))) {
                wd.reportTime = String(timeBuf);
            }
            sendWeatherPacket(wd, getWiFiRSSI(), isWiFiConnected());
            hasData = true;
        }
        lastUpdate = now;
    }

    // 3. WiFi 维护（事件驱动 + 非阻塞重连）
    handleWiFi();

    // 4. 每 10 秒发送一次 WiFi 状态（独立于天气数据，保证实时性）
    static unsigned long lastStatusSend = 0;
    if (now - lastStatusSend >= 10000) {
        sendStatusPacket(isWiFiConnected(), getWiFiIP(),
                         now / 1000, FW_VERSION);
        lastStatusSend = now;
    }

    delay(1000);
}
