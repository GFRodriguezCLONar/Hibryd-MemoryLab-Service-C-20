#include "utils.h"
#include <sstream>
#include <iomanip>
#include <string>
#include <windows.h>

// ============================================================================
// Helpers de formateo (centrado, flechas, porcentajes, alineado)
// ============================================================================

/**
 * @file utils.cpp
 * @brief Centra un texto dentro de un ancho fijo.
 *
 * Calcula los espacios a izquierda y derecha para que el texto quede
 * visualmente centrado en un campo de longitud `ancho`.
 *
 * @param texto Texto a centrar.
 * @param ancho Ancho total de la celda o línea.
 * @return std::string Texto centrado con espacios de relleno.
 */
std::string centrarTexto(const std::string& texto, int ancho)
{
    int espaciosIzq = (ancho - (int)texto.size()) / 2;
    int espaciosDer = (ancho - (int)texto.size() + 1) / 2;

    std::ostringstream oss;
    oss << std::string(espaciosIzq, ' ')
        << texto
        << std::string(espaciosDer, ' ');
    return oss.str();
}

/**
 * @brief Formatea un delta numérico con flechas ↑ ↓.
 *
 * Convierte el valor numérico en un string acompañado de una flecha
 * que indica la dirección del cambio (↑ si es positivo, ↓ si es negativo).
 *
 * @param value Valor numérico del delta.
 * @param unit Unidad asociada (ej. "MB", "ms").
 * @return std::string Texto formateado con flecha y unidad.
 */
std::string FormatDelta(double value, const std::string& unit)
{
    long long iv = (long long)(value >= 0 ? value : -value);
    if (value > 0)  return std::string(u8"↑") + std::to_string(iv) + unit;
    if (value < 0)  return std::string(u8"↓") + std::to_string(iv) + unit;
    return std::string("0") + unit;
}

/**
 * @brief Formatea un delta porcentual con flechas ↑ ↓.
 *
 * Similar a FormatDelta, pero asume que el valor es un porcentaje.
 * Aplica el símbolo % automáticamente y muestra dos decimales.
 *
 * @param value Valor porcentual del delta.
 * @return std::string Texto formateado con flecha y símbolo %.
 */
std::string FormatDeltaPct(double value)
{
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    if (value > 0)       oss << u8"↑" << value << "%";
    else if (value < 0)  oss << u8"↓" << -value << "%";
    else                 oss << "0.00%";
    return oss.str();
}

/**
 * @brief Calcula la longitud visual de un string UTF-8.
 *
 * Cuenta los caracteres visibles considerando que los bytes
 * con el patrón 10xxxxxx son parte de un multibyte y no deben
 * incrementar la longitud visual.
 *
 * @param s Cadena en UTF-8.
 * @return int Longitud visual (número de columnas ocupadas).
 */
int Utf8DisplayLen(const std::string& s)
{
    int count = 0;
    for (unsigned char c : s)
    {
        // Si el byte no es continuación (0x80..0xBF), cuenta como carácter visible
        if ((c & 0xC0) != 0x80) ++count;
    }
    return count;
}

/**
 * @brief Alinea texto a la derecha dentro de una celda.
 *
 * Rellena con espacios a la izquierda para que el texto quede
 * alineado a la derecha en un campo de longitud `width`.
 * Considera la longitud visual en UTF-8 para no desfasar
 * caracteres multibyte.
 *
 * @param text Texto a alinear.
 * @param width Ancho total de la celda.
 * @return std::string Texto alineado a la derecha.
 */
std::string RightCell(const std::string& text, int width)
{
    int dlen = Utf8DisplayLen(text);
    if (dlen >= width) return text;
    return std::string(width - dlen, ' ') + text;
}

// ============================================================================
// Lectura de configuración desde INI
// ============================================================================

/**
 * @brief Obtiene la ruta completa al archivo config.ini.
 *
 * El archivo INI se asume en la misma carpeta que el ejecutable
 * del servicio. Se construye la ruta automáticamente a partir
 * de la ubicación del módulo en ejecución.
 *
 * @return std::wstring Ruta completa al archivo config.ini.
 */
std::wstring ObtenerRutaINI()
{
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);

    std::wstring rutaExe(exePath);
    size_t pos = rutaExe.find_last_of(L"\\/");
    std::wstring carpeta = rutaExe.substr(0, pos);

    return carpeta + L"\\config.ini";
}

/**
 * @brief Lee un valor desde el archivo INI.
 *
 * Utiliza la API de Windows GetPrivateProfileStringW para obtener
 * el valor asociado a una clave dentro de una sección.
 *
 * @param seccion Nombre de la sección (ej. "Paths").
 * @param clave   Nombre de la clave (ej. "EmptyStandbyList").
 * @param rutaINI Ruta completa al archivo INI.
 * @return std::wstring Valor leído o string vacío si no existe.
 */
std::wstring LeerValorINI(const std::wstring& seccion,
                          const std::wstring& clave,
                          const std::wstring& rutaINI)
{
    wchar_t buffer[MAX_PATH];
    DWORD chars = GetPrivateProfileStringW(
                      seccion.c_str(),
                      clave.c_str(),
                      L"",
                      buffer,
                      MAX_PATH,
                      rutaINI.c_str()
                  );
    return std::wstring(buffer, chars);
}
// ============================================================================
// Lectura especializada de parámetros desde INI
// ============================================================================

/**
 * @brief Obtiene la ruta de EmptyStandbyList.exe desde el INI.
 *
 * Lee la clave "EmptyStandbyList" dentro de la sección [Paths] del archivo
 * config.ini. Si la clave no existe o el archivo no está presente, retorna
 * string vacío y loguea el error con OutputDebugStringW.
 *
 * @param rutaINI Ruta completa al archivo config.ini.
 * @return std::wstring Ruta válida al ejecutable o string vacío si falla.
 */
std::wstring LeerRutaESL(const std::wstring& rutaINI)
{
    std::wstring esl = LeerValorINI(L"Paths", L"EmptyStandbyList", rutaINI);
    if (esl.empty())
    {
        OutputDebugStringW(L"MemoryLab: No se encontró EmptyStandbyList en INI\n");
        return L"";
    }
    return esl;
}

/**
 * @brief Obtiene la carpeta de salida para reportes desde el INI.
 *
 * Lee la clave "OutputDir" dentro de la sección [Reports]. Si no existe,
 * retorna string vacío y loguea el error. No valida existencia física del
 * directorio, esa verificación queda en main.cpp.
 *
 * @param rutaINI Ruta completa al archivo config.ini.
 * @return std::wstring Carpeta de salida o string vacío si falla.
 */
std::wstring LeerOutputDir(const std::wstring& rutaINI)
{
    std::wstring dir = LeerValorINI(L"Reports", L"OutputDir", rutaINI);
    if (dir.empty())
    {
        OutputDebugStringW(L"MemoryLab: OutputDir no definido en INI\n");
        return L"";
    }
    return dir;
}

/**
 * @brief Obtiene el intervalo de ejecución desde el INI en milisegundos.
 *
 * Lee la clave "CleanupInterval" dentro de la sección [Runtime] en formato HH:MM:SS.
 * Si no existe o no puede parsearse, retorna un valor por defecto de 30 segundos (30 000 ms).
 * Esto asegura un comportamiento consistente y evita confusión entre segundos y milisegundos.
 *
 * @param rutaINI Ruta completa al archivo config.ini.
 * @return int Intervalo en milisegundos (valor leído o 30 000 por defecto).
 */
int LeerIntervalo(const std::wstring& rutaINI)
{
    std::wstring val = LeerValorINI(L"Runtime", L"CleanupInterval", rutaINI);
    if (val.empty())
    {
        // @note Si la clave no está definida, se usa un valor seguro por defecto:
        // 30 segundos = 30 000 ms
        OutputDebugStringW(L"MemoryLab: CleanupInterval no definido, usando 30 segundos\n");
        return 30 * 1000;
    }

    // Intentar parsear formato HH:MM:SS → milisegundos
    int h = 0, m = 0, s = 0;
    if (swscanf(val.c_str(), L"%d:%d:%d", &h, &m, &s) == 3)
    {
        return ((h * 3600) + (m * 60) + s) * 1000;
    }
    else
    {
        // @note Si el formato es inválido, se retorna también el valor por defecto:
        // 30 segundos = 30 000 ms
        OutputDebugStringW(L"MemoryLab: CleanupInterval inválido, usando 30 segundos\n");
        return 30 * 1000;
    }
}
/**
 * @brief Lee el porcentaje de ejecución desde el INI.
 * @note Devuelve un entero que representa el % de RAM ocupada
 *       para disparar la limpieza. Si no está definido o es inválido,
 *       retorna 40 como valor base.
 */
int LeerPorcentajeEjecucion(const std::wstring& rutaINI)
{
    // Lee el valor como wstring desde la sección [Ejecution]
    std::wstring wval = LeerValorINI(L"Ejecution", L"CleanupIntervalPercent", rutaINI);

    if (wval.empty())
    {
        OutputDebugStringW(L"MemoryLab: Ejecution.CleanupIntervalPercent no definido, usando 40%\n");
        return 40;
    }

    try
    {
        // Convierte a std::string (UTF-8 compatible en contenido numérico) para usar trim()
        std::string sval(wval.begin(), wval.end());

        // Limpia espacios, tabs y saltos de línea para garantizar conversión a entero
        std::string limpio = trim(sval);

        // Maneja posible BOM al inicio (0xEF,0xBB,0xBF) si el INI tiene BOM
        if (limpio.size() >= 3 &&
            static_cast<unsigned char>(limpio[0]) == 0xEF &&
            static_cast<unsigned char>(limpio[1]) == 0xBB &&
            static_cast<unsigned char>(limpio[2]) == 0xBF)
        {
            limpio.erase(0, 3);
        }

        // Convierte a entero; std::stoi ignora espacios finales, pero ya limpiamos todo
        int percent = std::stoi(limpio);

        // Normaliza el rango por seguridad (opcional)
        if (percent < 0) percent = 0;
        if (percent > 100) percent = 100;

        return percent;
    }
    catch (const std::exception&)
    {
        OutputDebugStringW(L"MemoryLab: valor inválido en Ejecution.CleanupIntervalPercent, usando 40%\n");
        return 40;
    }
}

// @brief Convierte std::wstring a std::string (UTF-8)
std::string ws2s(const std::wstring& wstr)
{
    if (wstr.empty()) return "";
    int sizeNeeded = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(),
                                         (int)wstr.size(), nullptr, 0, nullptr, nullptr);
    std::string str(sizeNeeded, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(),
                        (int)wstr.size(), &str[0], sizeNeeded, nullptr, nullptr);
    return str;
}

// @brief Convierte un string a minúsculas
std::string toLower(const std::string& s)
{
    std::string result = s;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c)
    {
        return std::tolower(c);
    });
    return result;
}

// @brief Elimina espacios en blanco al inicio y al final
std::string trim(const std::string& s)
{
    size_t start = s.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\n\r");
    return s.substr(start, end - start + 1);
}

