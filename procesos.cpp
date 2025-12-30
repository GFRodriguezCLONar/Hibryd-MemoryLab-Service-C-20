#include "procesos.h"
#include <windows.h>
#include <tlhelp32.h>

/**
 * @file procesos.cpp
 * @brief Detecta procesos relevantes (navegadores y Copilot) en ejecución.
 *
 * La función recorre la lista de procesos activos en el sistema usando
 * CreateToolhelp32Snapshot y devuelve un string con los nombres de los
 * ejecutables detectados. Se consideran navegadores comunes (Chrome, Edge,
 * Brave, Vivaldi) y la aplicación Copilot. Si hay más de uno, se concatenan
 * separados por "; ".
 *
 * @note El valor devuelto nunca queda vacío si se detecta al menos un proceso
 * relevante. Esto permite que la variable browserActive se mantenga coherente
 * con la lógica de limpieza: si está vacío → limpieza intensiva habilitada;
 * si no está vacío → solo limpiezas simples.
 *
 * @return std::wstring con los nombres de procesos relevantes detectados,
 *         separados por "; " si hay más de uno. Si no se detecta ninguno,
 *         devuelve cadena vacía.
 */
std::wstring DetectBrowser()
{
    std::wstring encontrados;

    /// Crear snapshot de todos los procesos activos
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap == INVALID_HANDLE_VALUE) return L"";

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);

    /// Recorrer la lista de procesos
    if (Process32FirstW(hSnap, &pe))
    {
        do
        {
            std::wstring name = pe.szExeFile;
            std::wstring lower;
            for (wchar_t c : name) lower.push_back(towlower(c));

            /// @note Detección de navegadores conocidos
            bool esNavegador =
                lower.find(L"chrome")  != std::wstring::npos ||
                lower.find(L"msedge")  != std::wstring::npos ||
                lower.find(L"brave")   != std::wstring::npos ||
                lower.find(L"vivaldi") != std::wstring::npos;

            /// @note Detección de la aplicación Copilot
            bool esCopilot = lower.find(L"copilot") != std::wstring::npos;

            /// Filtrar procesos irrelevantes (webview, update)
            if ((esNavegador || esCopilot) &&
                lower.find(L"webview") == std::wstring::npos &&
                lower.find(L"update")  == std::wstring::npos &&
                lower.find(L"installer")== std::wstring::npos)
            {
                /// Concatenar resultados separados por "; "
                if (!encontrados.empty()) encontrados += L"; ";
                encontrados += name;
            }
        }
        while (Process32NextW(hSnap, &pe));
    }

    CloseHandle(hSnap);
    return encontrados;
}
