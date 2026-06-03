/**
 * @file lv_port_disp.c
 * LVGL display port for ST7789 (240x320, RGB565)
 */

#include "lvgl.h"
#include "mylcd.h"
#include "stdio.h"

/* 240 * 40 lines * 3 bytes (lv_color_t is RGB888 in v9) = 28800 bytes */
#define BUF_LINES  40
#define BUF_HOR    ST7789_W
#define BUF_SIZE   (BUF_HOR * BUF_LINES)

/* Buffer using lv_color_t (3 bytes per pixel in LVGL v9) */
static lv_color_t buf1[BUF_SIZE];

/**
 * LVGL flush callback — writes pixel data to ST7789 LCD via SPI.
 *
 * LVGL v9 uses RGB888 (3 bytes/pixel: B, G, R) internally.
 * ST7789 expects RGB565 (2 bytes/pixel), so we convert each pixel.
 */
static void flush_cb(lv_display_t * disp, const lv_area_t * area, uint8_t * px_map)
{
    uint32_t w = (uint32_t)(area->x2 - area->x1 + 1);
    uint32_t h = (uint32_t)(area->y2 - area->y1 + 1);
    uint32_t pixel_count = w * h;

    /* Set the write window on the ST7789 */
    ST7789_Cursor((unsigned int)area->x1, (unsigned int)area->y1,
                  (unsigned int)area->x2, (unsigned int)area->y2);

    /* Convert LVGL RGB888 -> ST7789 RGB565 and write each pixel */
    for (uint32_t i = 0; i < pixel_count; i++) {
        /* LVGL v9 px_map byte order: [B0, G0, R0, B1, G1, R1, ...] */
        uint8_t b = px_map[i * 3 + 0];
        uint8_t g = px_map[i * 3 + 1];
        uint8_t r = px_map[i * 3 + 2];
        uint16_t rgb565 = ((uint16_t)(r & 0xF8) << 8)
                        | ((uint16_t)(g & 0xFC) << 3)
                        | (b >> 3);
        ST7789_WriteColor(rgb565);
    }

    lv_display_flush_ready(disp);
}

void lv_port_disp_init(void)
{
    lv_display_t * disp;

    disp = lv_display_create(ST7789_W, ST7789_H);
    lv_display_set_flush_cb(disp, flush_cb);
    lv_display_set_buffers(disp, buf1, NULL, sizeof(buf1),
                           LV_DISPLAY_RENDER_MODE_PARTIAL);

    printf("LVGL disp init: %dx%d buf=%dB\r\n", ST7789_W, ST7789_H, (int)sizeof(buf1));
}
