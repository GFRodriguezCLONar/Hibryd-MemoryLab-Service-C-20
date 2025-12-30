#ifndef MEMORIA_H
#define MEMORIA_H

#include <windows.h>

/**
 * @file memoria.h
 * @brief Estructuras y funciones para obtener estado de memoria del sistema.
 *
 * Contiene la estructura MemoryStatus con unidades en megabytes (MB) y una función
 * para obtener el estado actual de la memoria física del sistema.
 */

/**
 * @brief Estado de memoria del sistema.
 *
 * Campos:
 * - totalMB: memoria total física disponible en megabytes.
 * - freeMB: memoria física libre en megabytes.
 * - usedMB: memoria utilizada en megabytes.
 * - percent: porcentaje de memoria utilizada (0.0 - 100.0).
 */
struct MemoryStatus
{
    DWORDLONG totalMB; /**< Memoria total en MB */
    DWORDLONG freeMB;  /**< Memoria libre en MB */
    DWORDLONG usedMB;  /**< Memoria usada en MB */
    double percent;    /**< Porcentaje usado (0.0 - 100.0) */
};

/**
 * @brief Obtiene el estado de memoria del sistema.
 *
 * @return MemoryStatus con valores en MB y percent calculado como (used/total*100).
 *
 * @note Implementación esperada usando GlobalMemoryStatusEx. En caso de fallo,
 *       documentar el comportamiento exacto (por ejemplo, retornar ceros).
 */
MemoryStatus GetMemoryStatus();

#endif
