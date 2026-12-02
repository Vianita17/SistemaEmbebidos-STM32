#ifndef VRMS_H
#define VRMS_H

#include <stdint.h> // uints
#include <stddef.h> // size_t
#include <math.h> // Para sacar raiz cuadrada.

float calcular_vrms(const uint16_t *buffer, size_t longitud); // Calcula VRMS. Creo que es obvio el nombre.

#endif