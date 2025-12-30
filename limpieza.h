#ifndef LIMPIEZA_H
#define LIMPIEZA_H

#include <string>
#include <fstream>

/**
 * @file limpieza.h
 * @brief Funciones para ejecutar comandos de limpieza externos y registrar su salida.
 *
 * Este header declara utilidades que permiten invocar ejecutables externos
 * encargados de tareas de limpieza y volcar información de progreso y resultados
 * a un stream de log provisto por el llamador.
 */

/**
 * @brief Ejecuta un comando de limpieza desde un ejecutable externo y registra la salida.
 *
 * Ejecuta el ejecutable en `exePath` con los argumentos especificados en `command`
 * y escribe información de ejecución y progreso en `logFile`.
 *
 * @param exePath Ruta completa al ejecutable a invocar (std::wstring, Windows.UTF-16).
 * @param command Cadena con argumentos o subcomando a pasar al ejecutable.
 * @param logFile Stream de salida (ej. std::ofstream) donde se registrarán los mensajes.
 *                Debe estar abierto y válido antes de llamar a la función.
 * @param reportPercentJump Si true, la función registrará cambios/discontinuidades en el
 *                          porcentaje de progreso. Valor por defecto: true.
 *
 * @note La función no abre ni cierra `logFile`; el llamador es responsable de su gestión.
 * @note Esta función está pensada para Windows (uso de std::wstring para rutas).
 */
void RunCleanCommand(const std::wstring& exePath,
                     const std::wstring& command,
                     std::ofstream& logFile,
                     bool reportPercentJump = true);

#endif
