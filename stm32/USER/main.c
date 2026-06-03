#include "mylcd.h"
#include "usart.h"
#include "usart2.h"
#include "weather.h"
#include "delay.h"
#include "string.h"
#include "stdio.h"

/**
 * 用 LCD 文字函数显示天气数据
 */
static void weather_display_text(void)
{
    const WeatherData_t *data = Weather_GetData();
    if (!data || !data->valid) return;

    /* 清屏 */
    ST7789_Clear(WHITE);

    /* 标题 */
    LCD_ShowString(30, 10, (const u8 *)"WEATHER STATION", BLUE, WHITE, 24, 0);

    /* 分割线 */

    /* 城市 */
    LCD_ShowString(10, 60, (const u8 *)"City: ", BLACK, WHITE, 16, 0);
    LCD_ShowString(70, 60, (const u8 *)data->city, BLACK, WHITE, 16, 0);

    /* 温度 */
    char temp_buf[32];
    sprintf(temp_buf, "Temp: %d C  ", data->temperature);
    if (data->temperature >= 30)
        LCD_ShowString(10, 90, (const u8 *)temp_buf, RED, WHITE, 24, 0);
    else if (data->temperature <= 10)
        LCD_ShowString(10, 90, (const u8 *)temp_buf, BLUE, WHITE, 24, 0);
    else
        LCD_ShowString(10, 90, (const u8 *)temp_buf, BLACK, WHITE, 24, 0);

    /* 天气状况 */
    LCD_ShowString(10, 130, (const u8 *)"Weather: ", BLACK, WHITE, 16, 0);
    LCD_ShowString(90, 130, (const u8 *)data->weather, BLACK, WHITE, 16, 0);

    /* 日期 */
    LCD_ShowString(10, 170, (const u8 *)"Date: ", GRAY, WHITE, 12, 0);
    LCD_ShowString(58, 170, (const u8 *)data->date, GRAY, WHITE, 12, 0);

    /* WiFi 状态 / ESP32 在线检测 */
    {
        char wifi_buf[32];
        uint16_t wifi_color;
        const char *wifi_label;

        if (!Weather_IsEsp32Online()) {
            wifi_label = "ESP32 Offline!";
            wifi_color = RED;
            sprintf(wifi_buf, "%s", wifi_label);
        } else if (data->wifi_connected) {
            wifi_label = "WiFi: Connected";
            wifi_color = GREEN;
            if (data->rssi != 0) {
                sprintf(wifi_buf, "%s  %d dBm", wifi_label, data->rssi);
            } else {
                sprintf(wifi_buf, "%s", wifi_label);
            }
        } else {
            wifi_label = "WiFi: Disconnected";
            wifi_color = RED;
            if (data->rssi != 0) {
                sprintf(wifi_buf, "%s  %d dBm", wifi_label, data->rssi);
            } else {
                sprintf(wifi_buf, "%s", wifi_label);
            }
        }
        LCD_ShowString(10, 210, (const u8 *)wifi_buf, wifi_color, WHITE, 12, 0);
    }

    /* 底部提示 */
    LCD_ShowString(30, 300, (const u8 *)"Update every 30min", GRAY, WHITE, 12, 0);

    printf("Weather displayed\r\n");
}

int main(void)
{
    /* ---------- 硬件初始化 ---------- */
    delay_init(168);

    // LCD 初始化
    ST7789_Init(WHITE, BLACK);

    // USART1 调试串口 (PA9/PA10)
    uart_init(115200);

    // USART2 连接 ESP32 (PA2/PA3)
    USART2_Init(9600);

    // 天气模块初始化
    Weather_Init();

    /* 显示等待提示 */
    ST7789_Clear(WHITE);
    LCD_ShowString(40, 10, (const u8 *)"WEATHER STATION", BLUE, WHITE, 24, 0);
    LCD_ShowString(30, 150, (const u8 *)"Waiting for data...", GRAY, WHITE, 16, 0);

    /* 等待 ESP32 就绪 */
    delay_ms(3000);

    // 通知 ESP32 立即获取天气
    USART2_SendString("{\"cmd\":\"fetch\"}\r\n");
    printf("Sent FETCH command to ESP32\r\n");

    /* ---------- 主循环 ---------- */
    while (1)
    {
        // 检查是否有新数据
        if (USART2_RxComplete())
        {
            printf("Received: %s\r\n", USART2_RX_BUF);

            // 解析数据 (返回 1=天气, 2=状态更新)
            uint8_t parse_result = Weather_Parse((const char *)USART2_RX_BUF);

            if (parse_result == 1 || parse_result == 2)
            {
                // 更新 LCD 显示
                weather_display_text();
                printf("Weather displayed (result=%d)\r\n", parse_result);
            }
            else
            {
                printf("Parse failed!\r\n");
            }

            // 重置接收状态
            USART2_RxReset();
        }

        // ESP32 在线检测 tick (100ms/次, 30秒无数据=离线)
        Weather_UpdateTick();

        delay_ms(100);
    }
}
