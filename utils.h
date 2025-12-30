#ifndef UTILS_H
#define UTILS_H
#pragma once

#include <string>
#include <algorithm>
#include <cctype>
#include <windows.h>   // para WideCharToMultiByte

/**
 * @file utils.h
 * @brief Funciones utilitarias de formato y presentación de texto para reportes y logs.
 *
 * Este header centraliza utilidades comunes como centrado de texto,
 * formateo de deltas con flechas, cálculo de longitud visual en UTF-8
 * y alineación de celdas. También contiene helpers para lectura de configuración
 * desde un archivo INI.
 */

// ============================================================================
// Conversión y normalización de strings
// ============================================================================
/**
 * @brief Convierte std::wstring a std::string (UTF-8).
 *
 * @param wstr Cadena wide (UTF-16 en Windows).
 * @return std::string con la codificación UTF-8.
 */
std::string ws2s(const std::wstring& wstr);

/**
 * @brief Convierte un string a minúsculas.
 *
 * @param s Cadena origen.
 * @return Nueva cadena en minúsculas.
 */
std::string toLower(const std::string& s);

/**
 * @brief Elimina espacios en blanco al inicio y al final.
 *
 * @param s Cadena origen.
 * @return Cadena recortada.
 */
std::string trim(const std::string& s);

// ============================================================================
// Helpers de formato
// ============================================================================
/**
 * @brief Centra un texto dentro de un ancho dado rellenando con espacios.
 * @param texto Texto a centrar.
 * @param ancho Ancho total de la celda.
 * @return Texto centrado con padding.
 */
std::string centrarTexto(const std::string& texto, int ancho);

/**
 * @brief Formatea un delta numérico con unidad y símbolo de cambio.
 * @param value Incremento/Decremento.
 * @param unit Unidad (p. ej. "MB").
 * @return Cadena formateada representando el delta.
 */
std::string FormatDelta(double value, const std::string& unit);

/**
 * @brief Formatea un delta en porcentaje con signo y dos decimales.
 * @param value Porcentaje (por ejemplo 12.34).
 * @return Cadena formateada con el porcentaje y signo.
 */
std::string FormatDeltaPct(double value);

/**
 * @brief Calcula la longitud visual (en columnas) de una cadena UTF-8.
 * @param s Cadena en UTF-8.
 * @return Longitud de visualización (número de columnas ocupadas).
 */
int Utf8DisplayLen(const std::string& s);

/**
 * @brief Alinea texto a la derecha en una celda de ancho fijo rellenando con espacios.
 * @param text Texto a alinear.
 * @param width Ancho de la celda.
 * @return Texto alineado a la derecha.
 */
std::string RightCell(const std::string& text, int width);

// ============================================================================
// Lectura de configuración desde INI
// ============================================================================
/**
 * @brief Obtiene la ruta al archivo config.ini usado por el servicio.
 * @return Ruta completa al INI en formato std::wstring.
 */
std::wstring ObtenerRutaINI();

/**
 * @brief Lee un valor del INI dada la sección y la clave.
 * @param seccion Sección en el INI (p. ej. L"General").
 * @param clave Nombre de la clave.
 * @param rutaINI Ruta al archivo INI.
 * @return Valor leído como std::wstring (cadena vacía si no existe).
 */
std::wstring LeerValorINI(const std::wstring& seccion,
                          const std::wstring& clave,
                          const std::wstring& rutaINI);

/**
 * @brief Lee la ruta al ejecutable ESL desde el INI.
 * @param rutaINI Ruta al archivo INI.
 * @return Ruta al ejecutable ESL como std::wstring.
 */
std::wstring LeerRutaESL(const std::wstring& rutaINI);

/**
 * @brief Lee el directorio de salida (output) desde el INI.
 * @param rutaINI Ruta al archivo INI.
 * @return Ruta del directorio de salida como std::wstring.
 */
std::wstring LeerOutputDir(const std::wstring& rutaINI);

/**
 * @brief Lee el intervalo de ejecución (en milisegundos) desde el INI.
 * @param rutaINI Ruta al archivo INI.
 * @return Intervalo en milisegundos (int). Debe documentarse el valor por defecto en el README/INI.
 */
int LeerIntervalo(const std::wstring& rutaINI);

/**
 * @brief Lee el porcentaje de ejecución desde el INI (valor entero 0-100).
 * @param rutaINI Ruta al archivo INI.
 * @return Porcentaje de ejecución como entero.
 */
int LeerPorcentajeEjecucion(const std::wstring& rutaINI);

#endif // UTILS_H
