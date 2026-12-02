#include "lcd.h"
#include "delay.h"


void lcd_gpio_init(void){
	rcc_periph_clock_enable(RCC_GPIOB); 
	gpio_set_mode(GPIOB, GPIO_MODE_OUTPUT_2_MHZ, GPIO_CNF_OUTPUT_PUSHPULL, GPIO5|GPIO6|GPIO7|GPIO8|GPIO9|GPIO15);
	gpio_clear(GPIOB,GPIO5|GPIO6|GPIO7|GPIO8|GPIO9|GPIO15);
}

void lcd_enviar_nibble(uint8_t nibble, uint8_t rs){
    if (rs == 1){
        gpio_set(GPIOB,GPIO9);       
    }else{
        gpio_clear(GPIOB,GPIO9);
    }
    if (nibble & 0x01) gpio_set(GPIOB, GPIO5); else gpio_clear(GPIOB, GPIO5); // D4
    if (nibble & 0x02) gpio_set(GPIOB, GPIO6); else gpio_clear(GPIOB, GPIO6); // D5
    if (nibble & 0x04) gpio_set(GPIOB, GPIO7); else gpio_clear(GPIOB, GPIO7); // D6
    if (nibble & 0x08) gpio_set(GPIOB, GPIO8); else gpio_clear(GPIOB, GPIO8); // D7
    gpio_set(GPIOB,GPIO15);
    delay_us(100);
    gpio_clear(GPIOB,GPIO15);
    delay_us(100);
}
void lcd_enviar_byte(uint8_t byte, uint8_t rs){
    uint8_t nibble_alto =  (byte >> 4 ) & 0x0F; // se divide el bhyte en 2 nibbles
    uint8_t nibble_bajo = byte & 0x0F;
    lcd_enviar_nibble(nibble_alto,rs);
    lcd_enviar_nibble(nibble_bajo,rs);
    
}
void lcd_init(void){
    delay_ms(40);
    lcd_enviar_nibble(0x3,0);//se envia 3 veces
    delay_ms(5);
    lcd_enviar_nibble(0x3,0);
    delay_us(150);
    lcd_enviar_nibble(0x3,0);
    delay_ms(5);
    lcd_enviar_nibble(0x2,0); //se cambia a 4 bits
    delay_us(150);
    lcd_enviar_byte(0x28,0);//funcion set
    delay_us(150);
    lcd_enviar_byte(0x08,0);//display off
    delay_us(150);
    lcd_enviar_byte(0x01,0);//display clear
    delay_ms(2);
    lcd_enviar_byte(0x06,0);
    delay_us(150);
    lcd_enviar_byte(0x0C,0);   
    delay_us(150);

}
void lcd_clear(void){
    lcd_enviar_byte(0x01,0);//display clear
    delay_ms(2);

}

void lcd_set_cursor(uint8_t linea, uint8_t columna) {
    uint8_t direccion;
    
    // 1. Asignar dirección base según la fila (asumiendo índice base 0: línea 0 y línea 1)
    if (linea == 0) {
        direccion = 0x00;  // Inicio de la primera línea en DDRAM
    } else {
        direccion = 0x40;  // Inicio de la segunda línea en DDRAM
    }
    
    // 2. Sumar el desplazamiento de la columna (0 a 15 en un LCD 16x2)
    direccion += columna;
    
    // 3. Activar el bit 7 para formar el comando "Set DDRAM Address"
    direccion |= 0x80;
    
    // 4. Enviar la dirección como comando (RS = 0)
    lcd_enviar_byte(direccion,0);    // Cambia 'lcd_cmd' por el nombre de tu función de comandos
    
    // 5. Esperar ~50 us a que el controlador procese la instrucción
    delay_us(50);          // Cambia por tu función de retardo
}
void lcd_print(const char *texto) {
    while (*texto != '\0') {       // Mientras el carácter actual no sea el fin de cadena
        lcd_enviar_byte(*texto,1);          // Envía el carácter actual (con RS = 1)
        delay_us(50);              // Espera ~50 us
        texto++;                   // Avanza al siguiente carácter
    }
}
