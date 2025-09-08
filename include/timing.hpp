// Autor: Jonathan Tubac
// Curso: CC3086 - Programación de Microprocesadores
// Fecha: 07/09/2025
// Propósito: Proveer un temporizador simple en segundos (double)
// basado en clock_gettime para medir rendimiento en las prácticas.

#pragma once
#include <ctime>

// Retorna el tiempo actual en segundos con alta resolución
inline double now_s(){
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}
