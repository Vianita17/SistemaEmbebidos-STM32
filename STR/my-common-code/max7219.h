#ifndef __MAX7219_HH /*Define Guard*/
#define __MAX7219_HH /*Evita errores de compilación al no incluir dos veces en un archivo*/
#include <libopencm3/stm32/spi.h>
#include <libopencm3/stm32/gpio.h>
#define REGISTRO_NO_OP 0x00
#define REGISTRO_APAGADO 0x0C
#define REGISTRO_MODO_DECODIFICAR   0x09
#define REGISTRO_INTENSIDAD 0x0A
#define REGISTRO_NUMEROS_DIGITOS 0x0B
#define REGISTRO_PRUEBA 0x0F

#define ERROR_VALOR 10

#define REGISTRO_DIGITO_0 0x01
#define REGISTRO_DIGITO_1 0x02
#define REGISTRO_DIGITO_2 0x03
#define REGISTRO_DIGITO_3 0x04
#define REGISTRO_DIGITO_4 0x05
#define REGISTRO_DIGITO_5 0x06
#define REGISTRO_DIGITO_6 0x07
#define REGISTRO_DIGITO_7 0x08

#define DECODIFICAR_DIGITOS_0            0x00
#define DECODIFICAR_DIGITOS_1            0x01
#define DECODIFICAR_DIGITOS_2            0x03
#define DECODIFICAR_DIGITOS_3            0x07
#define DECODIFICAR_DIGITOS_4            0x0F
#define DECODIFICAR_DIGITOS_5            0x1F
#define DECODIFICAR_DIGITOS_6            0x3F
#define DECODIFICAR_DIGITOS_7            0x7F
#define DECODIFICAR_DIGITOS_8            0xFF
#define MODO_PRUEBA 0x01

// constantes útiles
#define MODO_APAGADO 0x00
#define MODO_NORMAL 0x01

//#define SIN_DIGITO_0 0x00
#define MODO_PRUEBA 0x01
#define MODO_NO_PRUEBA 0x00
#define DIGITOS_1 0x00
#define DIGITOS_2 0x01
#define DIGITOS_3 0x02
#define DIGITOS_4 0x03
#define DIGITOS_5 0x04
#define DIGITOS_6 0x05
#define DIGITOS_7 0x06
#define DIGITOS_8 0x07

#define INTENSIDAD_1_32 0x00
#define INTENSIDAD_3_32 0x01
#define INTENSIDAD_5_32 0x02
#define INTENSIDAD_7_32 0x03
#define INTENSIDAD_9_32 0x04
#define INTENSIDAD_11_32 0x05
#define INTENSIDAD_13_32 0x06
#define INTENSIDAD_15_32 0x07
#define INTENSIDAD_17_32 0x08
#define INTENSIDAD_19_32 0x09
#define INTENSIDAD_21_32 0x0A
#define INTENSIDAD_23_32 0x0B
#define INTENSIDAD_25_32 0x0C
#define INTENSIDAD_27_32 0x0D
#define INTENSIDAD_29_32 0x0E
#define INTENSIDAD_31_32 0x0F

#define PUNTO_DECIMAL           0x80

//inicializa con comandos el max
void max7219_init(uint32_t,uint8_t,uint8_t,uint8_t);
void max7219_pruebas(uint32_t);
void max7219_limpiar(uint32_t);
void max7219_enviar(uint32_t,uint8_t, uint8_t);
uint8_t max7219_intensidad(uint32_t, uint8_t);
uint8_t max7219_decodificar(uint32_t, uint8_t);
uint8_t max7219_numeros_digitos(uint32_t,uint8_t);
uint8_t max7219_posicion_1digito(uint32_t, uint8_t, uint8_t, uint8_t);
uint8_t max7219_mostrar_numero(uint32_t, uint32_t, uint8_t);





#endif
