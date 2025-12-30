/**
 * @file memoria.cpp
 * @brief Implementación de funciones para obtener el estado de la memoria RAM.
 *
 * Este archivo contiene la definición de la función GetMemoryStatus(),
 * que utiliza la API de Windows para consultar la memoria física total,
 * libre, usada y el porcentaje de uso.
 *
 * @author Gabriel
 * @date 23/12/2025
 */

#include "memoria.h"

/**
 * @brief Obtiene el estado actual de la memoria RAM.
 *
 * La función consulta la API de Windows mediante GlobalMemoryStatusEx()
 * y calcula:
 * - Memoria total (MB)
 * - Memoria libre (MB)
 * - Memoria usada (MB)
 * - Porcentaje de uso (%)
 *
 * @return MemoryStatus Estructura con los valores de memoria total, libre,
 *         usada y porcentaje de uso.
 *
 * @note Esta función depende de la API de Windows y no es portable
 *       a otros sistemas operativos sin modificaciones.
 */
MemoryStatus GetMemoryStatus()
{
    MEMORYSTATUSEX st;
    st.dwLength = sizeof(st);
    GlobalMemoryStatusEx(&st);

    DWORDLONG totalMB = st.ullTotalPhys / 1024 / 1024;
    DWORDLONG freeMB  = st.ullAvailPhys / 1024 / 1024;
    DWORDLONG usedMB  = totalMB - freeMB;
    double percent    = (double)usedMB / (double)totalMB * 100.0;

    return { totalMB, freeMB, usedMB, percent };
}
