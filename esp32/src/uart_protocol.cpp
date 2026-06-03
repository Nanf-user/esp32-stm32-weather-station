#include "uart_protocol.h"
#include "config.h"
#include "ArduinoJson.h"

void uartProtocolInit(void)
{
    Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2);
    Serial.println("[UART] Serial2 initialized (9600 8N1)");
}

void sendWeatherPacket(const WeatherData &data, int rssi, bool wifiConnected)
{
    JsonDocument doc;

    doc["t"]    = "w";
    doc["city"] = getCityName();
    doc["tmp"]  = data.temperature;
    doc["wth"]  = data.weatherEN;
    doc["hum"]  = data.humidity;
    doc["time"] = data.reportTime.substring(0, 16);   // "YYYY-MM-DD HH:MM"
    doc["rssi"] = rssi;
    doc["wifi"] = wifiConnected ? 1 : 0;

    String packet;
    serializeJson(doc, packet);
    Serial2.print(packet + "\r\n");

    Serial.printf("[UART] Sent: %s\n", packet.c_str());
}

void sendStatusPacket(bool wifiConnected, const String &ip,
                      unsigned long uptimeSec, const String &fwVersion)
{
    JsonDocument doc;

    doc["t"]      = "s";
    doc["wifi"]   = wifiConnected ? 1 : 0;
    doc["ip"]     = ip;
    doc["uptime"] = uptimeSec;
    doc["fw"]     = fwVersion;

    String packet;
    serializeJson(doc, packet);
    Serial2.print(packet + "\r\n");

    Serial.printf("[UART] Status sent: %s\n", packet.c_str());
}

String readCommand(void)
{
    if (!Serial2.available()) {
        return "";
    }

    String cmd = Serial2.readStringUntil('\n');
    cmd.trim();

    if (cmd.length() > 0) {
        Serial.printf("[UART] Received: %s\n", cmd.c_str());
    }
    return cmd;
}
