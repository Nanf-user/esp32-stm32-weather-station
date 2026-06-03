/**
 * @file lv_port_disp.h
 * LVGL display port for ST7789 (240x320, RGB565)
 */

#ifndef LV_PORT_DISP_H
#define LV_PORT_DISP_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Initialize LVGL display driver
 * - Creates display (240x320)
 * - Allocates line buffer (240 * 10 * 2 bytes)
 * - Registers flush callback
 * Must be called after lv_init() and ST7789_Init()
 */
void lv_port_disp_init(void);

#ifdef __cplusplus
}
#endif

#endif /* LV_PORT_DISP_H */
