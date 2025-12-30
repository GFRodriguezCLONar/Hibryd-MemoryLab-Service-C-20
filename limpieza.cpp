/**
 * @file limpieza.cpp
 * @brief Funciones de limpieza de memoria mediante ejecución de EmptyStandbyList.exe.
 *
 * Este archivo forma parte del proyecto MemoryLab y contiene la implementación
 * de la función RunCleanCommand(), que permite ejecutar comandos de limpieza
 * de memoria usando el utilitario externo EmptyStandbyList.exe.
 *
 * La función aprovecha la API de Windows (CreateProcessW) para lanzar el proceso
 * de manera robusta, evitando problemas con rutas que contienen espacios y
 * asegurando la correcta ejecución de los comandos de limpieza.
 *
 * @author Gabriel
 * @date 23/12/2025
 */

#include "limpieza.h"
#include "memoria.h"
#include "procesos.h"
#include "utils.h"
#include <windows.h>
#include <vector>
#include <sstream>

/**
 * @brief Ejecuta EmptyStandbyList.exe con un comando específico de limpieza.
 *
 * Esta función lanza el proceso EmptyStandbyList.exe con el argumento de limpieza
 * indicado (ej. "workingsets", "modifiedpagelist"). Utiliza CreateProcessW en su
 * forma más robusta: pasando la ruta del ejecutable en lpApplicationName y los
 * argumentos separados en lpCommandLine. De esta manera se evita la necesidad de
 * comillas en la ruta y se asegura una ejecución correcta incluso si el path
 * contiene espacios.
 *
 * @param exePath Ruta completa al ejecutable EmptyStandbyList.exe.
 * @param command Comando de limpieza a ejecutar (ej. "workingsets").
 * @param logFile Referencia al archivo de log donde se escriben resultados.
 * @param reportPercentJump Si es true, reporta el salto porcentual de memoria antes/después.
 *
 * @note La función espera a que el proceso termine antes de continuar.
 *       En caso de error, escribe en el log, OutputDebugString y muestra un MessageBox de chequeo.
 *
 * @see GetMemoryStatus()
 * @see OutputDebugStringW()
 * @see MessageBoxW()
 */
void RunCleanCommand(const std::wstring& exePath,
                     const std::wstring& command,
                     std::ofstream& logFile,
                     bool reportPercentJump)
{
    /// Estado de memoria antes de ejecutar
    MemoryStatus before = GetMemoryStatus();

    /// Crear buffer mutable solo con los argumentos (espacio inicial recomendado)
    std::wstring cmdLine = L" " + command;
    std::vector<wchar_t> argBuffer(cmdLine.begin(), cmdLine.end());
    argBuffer.push_back(L'\0');

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};

    /// Ejecutar proceso de manera robusta: exePath en lpApplicationName, argumentos en lpCommandLine
    if (CreateProcessW(exePath.c_str(), argBuffer.data(),
                       nullptr, nullptr, FALSE,
                       CREATE_NO_WINDOW, nullptr, nullptr,
                       &si, &pi))
    {
        /// Esperar a que termine el proceso
        WaitForSingleObject(pi.hProcess, INFINITE);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);

        /// Estado de memoria después de ejecutar
        MemoryStatus after = GetMemoryStatus();

        if (reportPercentJump)
        {
            logFile << u8"✔ " << ws2s(command)
                    << ": Correcto (" << (int)before.percent << "% → "
                    << (int)after.percent << "%)\n";
        }
        else
        {
            logFile << u8"✔ " << ws2s(command) << ": Correcto\n";
        }
    }
    else
    {
        DWORD err = GetLastError();

        /// MessageBox de chequeo en caso de error
        std::wstringstream ss;
        ss << L"✘ Error al ejecutar: " << exePath << L" " << command
           << L"\nCódigo de error: " << err;
        MessageBoxW(nullptr, ss.str().c_str(), L"RunCleanCommand ERROR", MB_OK | MB_ICONERROR);

        logFile << u8"✘ " << ws2s(command) << ": Error al ejecutar (código "
                << err << ")\n";
        OutputDebugStringW(L"MemoryLab: fallo CreateProcessW en RunCleanCommand\n");
    }
}
