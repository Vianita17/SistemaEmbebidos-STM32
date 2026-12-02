#ifndef __LCD_HH
#define __LCD_HH
#include "FreeRTOS.h"
#include "task.h"
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>
void lcd_gpio_init(void);
void lcd_enviar_nibble(uint8_t,uint8_t);
void lcd_enviar_byte(uint8_t,uint8_t);
void lcd_init(void);
void lcd_clear(void);
void lcd_set_cursor(uint8_t, uint8_t);
void lcd_print(const char*);
#endif
