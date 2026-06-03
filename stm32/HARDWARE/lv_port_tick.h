/**
 * @file lv_port_tick.h
 * LVGL tick source using TIM7 (1ms interrupt)
 * SysTick is occupied by delay.c (polling mode), so we use TIM7.
 */

#ifndef LV_PORT_TICK_H
#define LV_PORT_TICK_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Initialize TIM7 as LVGL tick source (1ms period)
 * Provides lv_tick_inc(1) every 1ms via TIM7_IRQHandler
 */
void lv_port_tick_init(void);

#ifdef __cplusplus
}
#endif

#endif /* LV_PORT_TICK_H */
