#include "ntp_client.h"
#include "config.h"
#include "time.h"

bool initNTP(unsigned long timeout_ms)
{
    configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER);

    struct tm timeinfo;
    if (getLocalTime(&timeinfo, timeout_ms)) {
        Serial.printf("[NTP] Synced: %04d-%02d-%02d %02d:%02d:%02d\n",
                      timeinfo.tm_year + 1900,
                      timeinfo.tm_mon + 1,
                      timeinfo.tm_mday,
                      timeinfo.tm_hour,
                      timeinfo.tm_min,
                      timeinfo.tm_sec);
        return true;
    }

    Serial.println("[NTP] Sync failed");
    return false;
}

bool getTimeStr(char *buf, size_t bufSize)
{
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        return false;
    }
    strftime(buf, bufSize, "%Y-%m-%d %H:%M", &timeinfo);
    return true;
}

bool getCurrentTime(struct tm &out)
{
    return getLocalTime(&out);
}
