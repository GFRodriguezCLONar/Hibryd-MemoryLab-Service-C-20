/**
 * @file main.cpp
 * @brief Motor principal de limpieza de memoria para MemoryLab (modo servicio y modo manual).
 *
 * Este archivo implementa el motor principal de MemoryLab, capaz de:
 * - Ejecutarse como servicio residente de Windows (delegando en ServiceMain).
 * - Ejecutarse manualmente si no está bajo el Service Control Manager.
 * - Generar log diario en UTF-8 con BOM.
 * - Detectar navegadores y apps relevantes para modular la limpieza.
 * - Ejecutar comandos de limpieza escalonados según el porcentaje de RAM usada.
 *
 * Integración:
 * - Usa RunCleanCommand() definido en limpieza.cpp (mantiene su firma void).
 * - Interactúa con funciones utilitarias (INI, ruta ESL, log).
 *
 * @author Gabriel
 * @date 23/12/2025
 */

#include <algorithm>    ///< Para transform y normalización a minúsculas
#include <cctype>       ///< Para std::tolower
#include <windows.h>
#include <fstream>
#include <string>
#include <sstream>
#include <set>

#include "memoria.h"
#include "procesos.h"
#include "limpieza.h"
#include "log.h"
#include "utils.h"

///< Declaración de ServiceMain (definido en service.cpp)
void WINAPI ServiceMain(DWORD dwArgc, LPTSTR *lpszArgv);

///< -------------------------------------------------------------
///< Auxiliar: verificación de fecha de escritura del archivo
///< -------------------------------------------------------------

/**
 * @brief Verifica si un archivo fue escrito el mismo día que nowTime.
 *
 * Compara la fecha de última escritura del archivo (convertida a hora local)
 * con la fecha actual provista en nowTime.
 *
 * @param path   Ruta del archivo a verificar.
 * @param nowTime Fecha/hora actual en formato SYSTEMTIME.
 * @return true si el archivo fue escrito el mismo día, false en caso contrario.
 */
bool mismoDia(const std::string& path, const SYSTEMTIME& nowTime)
{
    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (!GetFileAttributesExA(path.c_str(), GetFileExInfoStandard, &fad))
        return false;

    FILETIME ft = fad.ftLastWriteTime;
    SYSTEMTIME stUTC{}, stLocal{};
    FileTimeToSystemTime(&ft, &stUTC);
    SystemTimeToTzSpecificLocalTime(nullptr, &stUTC, &stLocal);

    return (stLocal.wDay   == nowTime.wDay &&
            stLocal.wMonth == nowTime.wMonth &&
            stLocal.wYear  == nowTime.wYear);
}

///< -------------------------------------------------------------
///< Motor principal con trazas y lógica de escalonado
///< -------------------------------------------------------------

/**
 * @brief Motor principal de limpieza de MemoryLab (modo manual).
 *
 * Responsabilidades:
 * - Preparar y abrir el log diario (UTF-8 con BOM).
 * - Detectar procesos relevantes (navegadores y Copilot) para modular la limpieza.
 * - Validar la ruta de EmptyStandbyList (ESL) desde config.ini.
 * - Escalonar la limpieza según el porcentaje de RAM usada:
 *   - < 40%: no limpiar
 *   - 40–45%: MODERADA (workingsets)
 *   - 45–50%: MODERADA o INTENSIVA según actividad de navegador
 *   - ≥ 50%: INTENSIVA o EXTENDIDA según actividad de navegador
 *
 * @return int Código de salida: 0 éxito, 1 error de validación ESL, otro en caso de fallo.
 *
 * @note Mantiene RunCleanCommand como void (no se modifica limpieza.cpp).
 */
int RunMemoryLab()
{
    SYSTEMTIME nowTime{};
    GetLocalTime(&nowTime);

    ///< Obtener carpeta del ejecutable
    wchar_t exePath[MAX_PATH] {};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::wstring folder = exePath;
    size_t pos = folder.find_last_of(L"\\/");
    if (pos != std::wstring::npos)
    {
        folder = folder.substr(0, pos);
    }

    ///< Construir ruta del log
    std::wstring wpath = folder + L"\\MemoryLab.txt";
    std::string  logPath = ws2s(wpath);
    std::ofstream logFile;

    ///< Pregunta si el archivo MemoryLab.txt existe:
    ///< Si no existe, lo crea y escribe encabezado y corrida.
    ///< @note Solo guarda el resultaod del dia en curso, al cambiar de dia se reinicia el archivo.
    ///< Si existe, escribe solo corrida.
    if (!mismoDia(logPath, nowTime))
    {
        ///< Nuevo archivo: trunc + binario
        logFile.open(logPath, std::ios::binary | std::ios::trunc);
        escribirEncabezado(logFile, nowTime);
        escribirInicioCorrida(logFile, nowTime);
    }
    else
    {
        ///< Archivo existente: append + binario
        logFile.open(logPath, std::ios::binary | std::ios::app);
        escribirInicioCorrida(logFile, nowTime);
    }

    ///< Si por alguin motivo no puede abrir el archivo, envia error en pantalla.
    ///< @note Solo aplicable a ejecucion manual no a servicio.
    if (!logFile.is_open())
    {
        OutputDebugStringW(L"MemoryLab: no se pudo abrir el log en carpeta del ejecutable\n");
    }



    ///< Estado inicial de memoria
    MemoryStatus initial = GetMemoryStatus();

    ///< Detección de procesos relevantes (navegadores y Copilot)
    std::wstring browser = DetectBrowser();
    bool browserActive = !browser.empty();
    ///< Pregunta si Browser devuelve TRUE / VERDADERO
    if (browserActive)
    {
        std::string lista = ws2s(browser);
        std::stringstream ss(lista);
        std::string item;
        std::set<std::string> vistos;

        while (std::getline(ss, item, ';'))
        {
            std::string limpio = trim(item);
            std::string lower  = toLower(limpio);

            if (vistos.count(lower)) continue;
            vistos.insert(lower);
            ///< Identifica si es app (Copilot) o si es browser / navegador.
            if (lower.find("copilot.exe") != std::string::npos)
                logFile << u8"⚠ APP activa detectada: " << limpio << "\n";
            else
                logFile << u8"⚠ Navegador activo detectado: " << limpio << "\n";
        }
        logFile << "\n";
        ///< Genera salida por consola, solo ejecutable no servicio.
        OutputDebugStringW(L"MemoryLab: procesos relevantes detectados\n");
    }

    ///< Ruta de EmptyStandbyList desde config.ini
    std::wstring rutaINI = ObtenerRutaINI();
    const std::wstring esl = LeerRutaESL(rutaINI);


    DWORD attrs = GetFileAttributesW(esl.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & FILE_ATTRIBUTE_DIRECTORY))
    {
        std::wstringstream ss;
        ss << L"MemoryLab: ESL no encontrado o es un directorio -> " << esl << L"\n";
        OutputDebugStringW(ss.str().c_str());
        return 1;
    }
    else
    {
        std::wstringstream ss;
        ss << L"MemoryLab: ESL encontrado correctamente -> " << esl << L"\nAtributos: " << attrs;
        OutputDebugStringW(ss.str().c_str());
    }

    ///< Escalonado de limpieza
    std::string conclusion = u8"❌ CONCLUSIÓN FINAL: No se aplica limpieza (<40%).";

    if (initial.percent < 40)
    {
        OutputDebugStringW(L"MemoryLab: RAM usada < 40%, no se limpia\n");
    }
    else if (initial.percent >= 40 && initial.percent < 45)
    {
        RunCleanCommand(esl, L"workingsets", logFile, true);
        conclusion = u8"✔ CONCLUSIÓN FINAL: Limpieza MODERADA aplicada.";
    }
    else if (initial.percent >= 45 && initial.percent < 50)
    {
        if (browserActive)
        {
            RunCleanCommand(esl, L"workingsets", logFile, true);
            conclusion = u8"✔ CONCLUSIÓN FINAL: Limpieza INTENSIVA pospuesta (navegador activo). Limpieza MODERADA aplicada.";
        }
        else
        {
            RunCleanCommand(esl, L"workingsets", logFile, true);
            RunCleanCommand(esl, L"modifiedpagelist", logFile, true);
            conclusion = u8"✔ CONCLUSIÓN FINAL: Limpieza INTENSIVA aplicada.";
        }
    }
    else ///< initial.percent >= 50
    {
        if (browserActive)
        {
            RunCleanCommand(esl, L"workingsets", logFile, true);
            RunCleanCommand(esl, L"modifiedpagelist", logFile, true);
            conclusion = u8"✔ CONCLUSIÓN FINAL: Limpieza EXTENDIDA pospuesta (navegador activo). Limpieza INTENSIVA aplicada.";
        }
        else
        {
            RunCleanCommand(esl, L"workingsets", logFile, true);
            RunCleanCommand(esl, L"modifiedpagelist", logFile, true);
            RunCleanCommand(esl, L"priority0standbylist", logFile, false);
            conclusion = u8"✔ CONCLUSIÓN FINAL: Limpieza EXTENDIDA aplicada.";
        }
    }

    ///</< Escribir conclusión y resumen
    escribirConclusion(logFile, conclusion);
    MemoryStatus final = GetMemoryStatus();
    escribirTabla(logFile, initial, final);
    escribirResumen(logFile, initial, final);
    escribirProximaCorrida(logFile, nowTime);

    logFile.close();
    return 0;
}

///< -------------------------------------------------------------
///< Punto de entrada principal con wrapper (MinGW)
///< -------------------------------------------------------------

/**
 * @brief Punto de entrada principal exigido por MinGW.
 *
 * Define WinMain porque el runtime de MinGW lo requiere. Internamente
 * redirige a wWinMain para trabajar en Unicode, asegurando compatibilidad
 * tanto en Code::Blocks como en VS Code.
 *
 * @note WinMain recibe lpCmdLine en ANSI (LPSTR). Se convierte a wide string
 *       y se pasa a wWinMain.
 */
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    return wWinMain(hInstance, hPrevInstance, GetCommandLineW(), nCmdShow);
}

///< -------------------------------------------------------------
///< Entrada principal en Unicode
///< -------------------------------------------------------------

/**
 * @brief Función de entrada estándar para aplicaciones Windows en modo UNICODE.
 *
 * Implementa la lógica de arranque:
 * - Si corre bajo el SCM como servicio, delega en ServiceMain().
 * - Si no, ejecuta el motor manual RunMemoryLab().
 *
 * @return int Código de salida del proceso: 0 si corre como servicio,
 *         o el retorno de RunMemoryLab si corre manualmente.
 */
int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow)
{
    SERVICE_TABLE_ENTRY ServiceTable[] =
    {
        { TEXT("MemoryLabService"), (LPSERVICE_MAIN_FUNCTION)ServiceMain },
        { nullptr, nullptr }
    };

    if (StartServiceCtrlDispatcher(ServiceTable))
        return 0; ///< corre como servicio

    return RunMemoryLab(); ///< ejecutado manualmente
}

