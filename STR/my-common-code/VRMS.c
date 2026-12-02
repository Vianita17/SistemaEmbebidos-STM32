#include "vrms.h"
#include <stdint.h>
#include <stddef.h>
#include <math.h>

float calcular_vrms(const uint16_t *buffer, size_t longitud) {
 if (buffer == NULL || longitud == 0) {
  return 0;
 }
 
 float suma = 0;
 for (size_t i = 0; i < longitud; i++) {
  float x_i = (float)buffer[i];
  float termino = (330.0 * (x_i - 2048.0)) / 4095.0;
  suma += (termino * termino);
 }
 float vrms = sqrtf(suma / (float)longitud);
 return vrms;
}