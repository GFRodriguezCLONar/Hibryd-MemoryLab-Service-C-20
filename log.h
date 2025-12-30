#ifndef LOG_H
#define LOG_H

#include <string>
#include <fstream>
#include <windows.h>
#include "memoria.h"

/**
 * @file log.h
 * @brief Funciones para escribir entradas y secciones en el archivo de log del servicio.
 *
 * Provee utilidades para formatear y registrar encabezados diarios, inicio de
 * corrida, tablas de estado, resúmenes y la estimación de la próxima ejecución.
 */

/**
 * @brief Escribe el encabezado inicial del archivo de log al comenzar un nuevo día.
 *
 * Agrega una cabecera que indica la fecha y cualquier metadato inicial necesario.
 *
 * @param logFile Stream de salida donde se escribirá el encabezado. Debe estar abierto.
 * @param nowTime Hora actual del sistema (SYSTEMTIME) usada para formatear la cabecera.
 *
 * @note No cierra el stream; el llamador es responsable de la apertura/cierre.
 */
void escribirEncabezado(std::ofstream& logFile, const SYSTEMTIME& nowTime);

/**
 * @brief Escribe la sección de inicio de corrida en el log (acumulado el mismo día).
 *
 * Registra información de inicio asociada a una ejecución del servicio dentro del
 * mismo día (por ejemplo contadores acumulados o parámetros iniciales).
 *
 * @param logFile Stream de salida donde se escribirá la información. Debe estar abierto.
 * @param nowTime Hora de inicio de la corrida (SYSTEMTIME).
 */
void escribirInicioCorrida(std::ofstream& logFile, const SYSTEMTIME& nowTime);

/**
 * @brief Escribe una conclusión o mensaje final en el log.
 *
 * @param logFile Stream de salida donde se escribirá la conclusión. Debe estar abierto.
 * @param conclusion Texto de la conclusión o resumen final.
 */
void escribirConclusion(std::ofstream& logFile, const std::string& conclusion);

/**
 * @brief Escribe una tabla de estado inicial y final en el log.
 *
 * Formatea y escribe una tabla comparativa con el estado de memoria inicial y final.
 *
 * @param logFile Stream de salida donde se escribirá la tabla. Debe estar abierto.
 * @param initial Estado de memoria inicial (MemoryStatus).
 * @param final Estado de memoria final (MemoryStatus).
 */
void escribirTabla(std::ofstream& logFile, const MemoryStatus& initial, const MemoryStatus& final);

/**
 * @brief Escribe un resumen ejecutivo de la corrida en el log.
 *
 * Incluye métricas clave y observaciones derivadas de la comparación entre el estado
 * inicial y final.
 *
 * @param logFile Stream de salida donde se escribirá el resumen. Debe estar abierto.
 * @param initial Estado de memoria inicial (MemoryStatus).
 * @param final Estado de memoria final (MemoryStatus).
 */
void escribirResumen(std::ofstream& logFile, const MemoryStatus& initial, const MemoryStatus& final);

/**
 * @brief Escribe en el log el detalle de la próxima corrida del servicio.
 *
 * Calcula y muestra la hora estimada de la próxima ejecución basada en la hora actual
 * y la lógica de intervalos implementada por el servicio.
 *
 * @param logFile Stream de salida donde se escribe el log. Debe estar abierto.
 * @param nowTime Hora actual del sistema (SYSTEMTIME) usada como referencia.
 *
 * @note La firma actual no recibe explícitamente el intervalo en milisegundos; si
 *       la lógica requiere ese valor, considerar añadir un parámetro.
 */
void escribirProximaCorrida(std::ofstream& logFile, const SYSTEMTIME& nowTime);

#endif
