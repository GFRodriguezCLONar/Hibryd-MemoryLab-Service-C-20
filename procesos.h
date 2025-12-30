#ifndef PROCESOS_H
#define PROCESOS_H

#include <string>

/**
 * @file procesos.h
 * @brief Funciones relacionadas con procesos y detección de aplicaciones del sistema.
 */

/**
 * @brief Detecta el navegador principal instalado en el sistema.
 *
 * Revisa heurísticas típicas (registro, procesos conocidos, rutas) y devuelve
 * una cadena con el identificador o nombre del navegador detectado.
 *
 * @return std::wstring con el nombre o identificador del navegador (p. ej. L"chrome").
 *         Si no se detecta ninguno, puede retornar cadena vacía.
 *
 * @note Dependiente de Windows; la detección puede variar según versiones y configuraciones.
 */
std::wstring DetectBrowser();

#endif
