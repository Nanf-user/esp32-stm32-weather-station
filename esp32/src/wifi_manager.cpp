#include "wifi_manager.h"
#include "secrets.h"

// ---- 内部状态 ----
static bool wifi_connected = false;
static unsigned long last_reconnect_attempt = 0;
#define WIFI_RECONNECT_INTERVAL 30000   // 重连间隔 30 秒

// ---- WiFi 事件回调 ----
static void onWiFiEvent(WiFiEvent_t event)
{
    switch (event) {
        case ARDUINO_EVENT_WIFI_STA_GOT_IP:
            wifi_connected = true;
            Serial.println("WiFi Connected!");
            Serial.printf("IP: %s\n", WiFi.localIP().toString().c_str());
            break;

        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            wifi_connected = false;
            Serial.println("WiFi Disconnected!");
            break;

        default:
            break;
    }
}

// ---- Public API ----

void initWiFi(void)
{
    Serial.println("Connecting WiFi...");
    Serial.printf("SSID: %s\n", WIFI_SSID);

    // 注册事件回调
    WiFi.onEvent(onWiFiEvent);

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    int retry = 0;
    while (WiFi.status() != WL_CONNECTED && retry < 40) {
        delay(500);
        Serial.print(".");
        retry++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        wifi_connected = true;
        Serial.println("\nWiFi Connected!");
        Serial.printf("IP: %s\n", WiFi.localIP().toString().c_str());
    } else {
        wifi_connected = false;
        Serial.println("\nWiFi Failed!");
    }
}

bool isWiFiConnected(void)
{
    return (WiFi.status() == WL_CONNECTED);
}

String getWiFiIP(void)
{
    return WiFi.localIP().toString();
}

int getWiFiRSSI(void)
{
    if (isWiFiConnected()) {
        return WiFi.RSSI();
    }
    return 0;
}

String getWiFiSSID(void)
{
    return String(WIFI_SSID);
}

void handleWiFi(void)
{
    if (!isWiFiConnected()) {
        unsigned long now = millis();
        if (now - last_reconnect_attempt >= WIFI_RECONNECT_INTERVAL) {
            last_reconnect_attempt = now;
            Serial.println("Reconnecting WiFi...");
            WiFi.reconnect();
        }
    }
}
