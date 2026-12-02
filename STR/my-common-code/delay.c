#include "delay.h"
volatile uint32_t milisegundo = 0;

void delay_ms(uint32_t tiempo){
    vTaskDelay(pdMS_TO_TICKS(tiempo) + 1);   // + 1 tick: vTaskDelay puede esperar casi un tick menos de lo pedido
}



void delay_us_config(void){ // se configura todo para el TIM (use TIM3 porque creo que arturo iba a usar un TIM)
    rcc_periph_clock_enable(RCC_TIM3);
    timer_disable_counter(TIM3);
    timer_set_mode(TIM3,TIM_CR1_CKD_CK_INT,TIM_CR1_CMS_EDGE,TIM_CR1_DIR_UP);
    timer_set_prescaler(TIM3,71);
    timer_set_period(TIM3, 65535);
    timer_generate_event(TIM3,TIM_EGR_UG);
    timer_enable_counter(TIM3);
}
void delay_us( uint16_t espera){
    uint16_t contador_inicial = timer_get_counter(TIM3);
    uint16_t contador_Act = 0;
    while(contador_Act<espera){
        contador_Act = timer_get_counter(TIM3);
        contador_Act = contador_Act-contador_inicial ;
    }
        
}
uint32_t millis(void) {
    return milisegundo;
}
