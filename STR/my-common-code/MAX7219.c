#include "max7219.h"
void max7219_init(uint32_t puerto_spi,uint8_t intensidad,uint8_t modo_decodificacion,uint8_t numero_digitos){
    max7219_enviar(puerto_spi, REGISTRO_INTENSIDAD,intensidad);
    max7219_enviar(puerto_spi, REGISTRO_MODO_DECODIFICAR,modo_decodificacion);
    max7219_enviar(puerto_spi,REGISTRO_NUMEROS_DIGITOS,numero_digitos);
    max7219_enviar(puerto_spi,REGISTRO_PRUEBA,MODO_NO_PRUEBA);
    max7219_enviar(puerto_spi,REGISTRO_APAGADO,MODO_NORMAL);
}


void max7219_pruebas(uint32_t puerto_spi){
    max7219_enviar(puerto_spi, REGISTRO_PRUEBA, MODO_PRUEBA);
}
void max7219_limpiar(uint32_t puerto_spi){
    max7219_mostrar_numero(puerto_spi,0, -1);
}

void max7219_enviar(uint32_t puerto_spi,uint8_t registro,uint8_t datos){
    gpio_clear(GPIOA,GPIO4);
    spi_write(puerto_spi, registro);
    while(!(SPI_SR(puerto_spi) & SPI_SR_TXE));
    spi_write(puerto_spi,datos);
    while(!(SPI_SR(puerto_spi) & SPI_SR_TXE));
    while((SPI_SR(puerto_spi) & SPI_SR_BSY));
    gpio_set(GPIOA,GPIO4);
}
uint8_t max7219_intensidad(uint32_t puerto_spi, uint8_t intensidad){
    max7219_enviar(puerto_spi, REGISTRO_INTENSIDAD, intensidad);
    return intensidad;
}
uint8_t max7219_decodificar(uint32_t puerto_spi, uint8_t modo_decodificacion){
    max7219_enviar(puerto_spi, REGISTRO_MODO_DECODIFICAR, modo_decodificacion);
    return modo_decodificacion;
}
uint8_t max7219_numeros_digitos(uint32_t puerto_spi, uint8_t numero_digitos){
    max7219_enviar(puerto_spi, REGISTRO_NUMEROS_DIGITOS, numero_digitos);
    return numero_digitos;
}

uint8_t max7219_posicion_1digito(uint32_t puerto_spi, uint8_t numero_digito, uint8_t dato, uint8_t posicion_punto){
 if(dato > 9)
   return ERROR_VALOR;
 if(posicion_punto)
  dato |= PUNTO_DECIMAL;
 max7219_enviar(puerto_spi, numero_digito, dato);
 return dato;
}
    
uint8_t max7219_mostrar_numero (uint32_t puerto_spi, uint32_t numero, uint8_t posicion_punto){
 int aux =  numero;
 uint8_t activar_dp;
 for (int i=REGISTRO_DIGITO_0; i<=REGISTRO_DIGITO_7; ++i){
  activar_dp = (i == (REGISTRO_DIGITO_0 + posicion_punto)) ? 1 : 0;
  max7219_posicion_1digito(puerto_spi,i,aux%10, activar_dp);
  aux /=10; 
 }
 return numero;
}    

