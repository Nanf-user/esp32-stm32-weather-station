/**
 * @file lv_port_tick.c
 * LVGL tick source using TIM7 (1ms interrupt)
 *
 * SysTick is occupied by delay.c (polling mode for delay_us/delay_ms),
 * so we use TIM7 (basic timer) as LVGL's tick source.
 *
 * TIM7 clock: APB1 timer clock = 84 MHz (168 MHz / 2)
 * Prescaler: 84 - 1  => 1 MHz counter
 * Period: 1000 - 1   => 1 ms interrupt
 */

#include "stm32f4xx.h"
#include "lvgl.h"

void lv_port_tick_init(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* Enable TIM7 clock */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM7, ENABLE);

    /* TIM7 time base: 84 MHz / 84 = 1 MHz, period 1000 => 1 kHz (1 ms) */
    TIM_TimeBaseStructure.TIM_Prescaler = 84 - 1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseStructure.TIM_Period = 1000 - 1;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM7, &TIM_TimeBaseStructure);

    /* Enable update interrupt */
    TIM_ITConfig(TIM7, TIM_IT_Update, ENABLE);

    /* NVIC configuration */
    NVIC_InitStructure.NVIC_IRQChannel = TIM7_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    /* Start TIM7 */
    TIM_Cmd(TIM7, ENABLE);
}

/**
 * TIM7 interrupt handler - called every 1ms
 */
void TIM7_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM7, TIM_IT_Update) != RESET) {
        TIM_ClearITPendingBit(TIM7, TIM_IT_Update);
        lv_tick_inc(1);
    }
}
