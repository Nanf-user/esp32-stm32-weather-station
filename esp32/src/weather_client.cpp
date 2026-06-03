#include "weather_client.h"
#include "wifi_manager.h"
#include "secrets.h"
#include "HTTPClient.h"
#include "ArduinoJson.h"

// ---- 内部状态 ----
static String g_cityCode = "511300";      // 默认：南充
static String g_cityName = "Nanchong";

// ---- 天气翻译表 ----
struct WeatherMap {
    const char *chinese;
    const char *english;
};

static const WeatherMap weatherTable[] = {
    {"晴", "Sunny"},
    {"多云", "Cloudy"},
    {"阴", "Overcast"},
    {"小雨", "Light Rain"},
    {"中雨", "Mod. Rain"},
    {"大雨", "Heavy Rain"},
    {"暴雨", "Storm"},
    {"雷阵雨", "Thunder"},
    {"小雪", "Light Snow"},
    {"中雪", "Mod. Snow"},
    {"大雪", "Heavy Snow"},
    {"雨夹雪", "Sleet"},
    {"雾", "Foggy"},
    {"霾", "Haze"},
    {"浮尘", "Dust"},
    {"沙尘暴", "Sandstorm"},
    {NULL, NULL}    // 哨兵
};

static const char *translateWeather(const String &chinese)
{
    for (int i = 0; weatherTable[i].chinese != NULL; i++) {
        if (chinese.indexOf(weatherTable[i].chinese) >= 0) {
            return weatherTable[i].english;
        }
    }
    return "Unknown";
}

// ---- Public API ----

void setCity(const String &code, const String &name)
{
    g_cityCode = code;
    g_cityName = name;
}

String getCityCode(void) { return g_cityCode; }

String getCityName(void) { return g_cityName; }

WeatherData fetchWeather(void)
{
    WeatherData result = {"", "", 0, 0, "", false};

    if (!isWiFiConnected()) {
        Serial.println("[Weather] WiFi disconnected, skip fetch");
        return result;
    }

    HTTPClient http;
    String fullUrl = "https://restapi.amap.com/v3/weather/weatherInfo"
                     "?city=" + g_cityCode +
                     "&key=" + String(AMAP_API_KEY) +
                     "&extensions=base";

    Serial.println("[Weather] Fetching...");
    http.begin(fullUrl);
    http.setTimeout(10000);   // 10 秒超时

    int httpCode = http.GET();
    Serial.printf("[Weather] HTTP %d\n", httpCode);

    if (httpCode != 200) {
        http.end();
        return result;
    }

    String res = http.getString();
    http.end();

    // 解析 JSON
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, res);

    if (error) {
        Serial.printf("[Weather] JSON error: %s\n", error.c_str());
        return result;
    }

    // 检查高德 API 状态
    String status = doc["status"].as<String>();
    if (status != "1") {
        Serial.printf("[Weather] API error: %s\n",
                      doc["info"].as<String>().c_str());
        return result;
    }

    // 提取 lives[0]
    JsonObject live = doc["lives"][0];
    result.weatherCN   = live["weather"].as<String>();
    result.temperature = live["temperature"].as<int>();
    result.humidity    = live["humidity"].as<int>();   // 高德 base 不含湿度时为 0
    result.reportTime  = live["reporttime"].as<String>();
    result.weatherEN   = translateWeather(result.weatherCN);
    result.valid       = true;

    Serial.printf("[Weather] %s: %s, %dC, %d%%\n",
                  g_cityName.c_str(),
                  result.weatherEN.c_str(),
                  result.temperature,
                  result.humidity);

    return result;
}
