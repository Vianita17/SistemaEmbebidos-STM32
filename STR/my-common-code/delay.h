#ifndef __DELAY_HH
#define __DELAY_HH
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/timer.h>
#include <libopencm3/cm3/systick.h>
#include "FreeRTOS.h"
#include "task.h"
void delay_ms(uint32_t);
void delay_us_config(void);
void delay_us(uint16_t);
uint32_t millis(void); 
#endif
