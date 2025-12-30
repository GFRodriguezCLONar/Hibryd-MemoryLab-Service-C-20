#include "log.h"
#include "utils.h"
#include <iomanip>
#include <sstream>

/**
 * @file log.cpp
 * @brief Escribe el encabezado principal del reporte en el log.
 *
 * Genera un bloque visual que marca el inicio del reporte de ejecución.
 * El bloque incluye:
 * - Inserción del BOM UTF-8 para asegurar correcta codificación del archivo.
 * - Una línea superior de relleno con el carácter '='.
 * - Una línea centrada con el título "MemoryLab" seguido de la fecha actual.
 * - Una línea inferior de relleno con el carácter '='.
 *
 * @param logFile Stream de salida (ej. ofstream) donde se escribe el log.
 * @param nowTime Fecha/hora actual del sistema (estructura SYSTEMTIME).
 */
void escribirEncabezado(std::ofstream& logFile, const SYSTEMTIME& nowTime)
{
    /// Escribir BOM UTF-8 para garantizar que el archivo se interprete correctamente
    logFile << "\xEF\xBB\xBF"; /// BOM UTF-8

    /// Ancho total del encabezado para centrar el texto
    const int anchoEncabezado = 63;

    /// Línea superior con caracteres '=' para delimitar el bloque
    logFile << std::string(anchoEncabezado, '=') << "\n";

    /// Construir el título con la fecha actual formateada (DD/MM/YYYY)
    std::ostringstream titulo;
    titulo << "MemoryLab "
           << std::setw(2) << std::setfill('0') << nowTime.wDay << "/"
           << std::setw(2) << std::setfill('0') << nowTime.wMonth << "/"
           << nowTime.wYear;

    /// Usar la utilidad centrarTexto para centrar el título dentro del ancho definido
    logFile << centrarTexto(titulo.str(), anchoEncabezado) << "\n";

    /// Línea inferior con caracteres '=' para cerrar el bloque
    ///logFile << std::string(anchoEncabezado, '=') << "\n";
}

/**
 * @brief Escribe en el log el bloque de inicio de corrida.
 *
 * Genera un encabezado visual que marca el comienzo de una ejecución
 * del servicio. El bloque incluye:
 * - Una línea superior de relleno con el carácter '='.
 * - Una línea centrada con el título "Inicio de Corrida" y la hora actual.
 * - Un salto de línea adicional para separar visualmente del contenido siguiente.
 *
 * @param logFile Stream de salida (ej. ofstream) donde se escribe el log.
 * @param nowTime Hora actual del sistema (estructura SYSTEMTIME).
 */
void escribirInicioCorrida(std::ofstream& logFile, const SYSTEMTIME& nowTime)
{
    /// Ancho total del encabezado para centrar el texto
    const int anchoEncabezado = 63;

    /// Línea superior con caracteres '=' para delimitar el bloque
    logFile << std::string(anchoEncabezado, '=') << "\n";

    /// Construir el título con la hora actual formateada (HH:MM:SS)
    std::ostringstream inicioCorrida;
    inicioCorrida << "=== Inicio de Corrida "
                  << std::setw(2) << std::setfill('0') << nowTime.wHour << ":"
                  << std::setw(2) << std::setfill('0') << nowTime.wMinute << ":"
                  << std::setw(2) << std::setfill('0') << nowTime.wSecond
                  << " ===";

    /// Usar la utilidad centrarTexto para centrar el título dentro del ancho definido
    logFile << centrarTexto(inicioCorrida.str(), anchoEncabezado) << "\n\n";
}

/**
 * @brief Escribe la conclusión final del reporte en el log.
 *
 * Esta función imprime una línea de texto que resume o concluye
 * la ejecución del servicio. Se utiliza para cerrar el reporte
 * con un mensaje descriptivo o interpretativo generado previamente.
 *
 * @param logFile   Stream de salida (ej. ofstream) donde se escribe el log.
 * @param conclusion Texto de conclusión a registrar en el log.
 */
void escribirConclusion(std::ofstream& logFile, const std::string& conclusion)
{
    /// Escribir la conclusión seguida de un salto de línea
    logFile << conclusion << "\n";
}

/**
 * @brief Escribe una tabla comparativa de uso de memoria.
 *
 * Genera un bloque tabular en el log que muestra:
 * - RAM total (MB)
 * - RAM libre (MB)
 * - Porcentaje de uso (%)
 *
 * Para cada métrica se presentan tres columnas:
 * - Valor inicial
 * - Valor final
 * - Cambio (formateado con flechas ↑ ↓ y alineado a la derecha)
 *
 * @param logFile Stream de salida (ej. ofstream) donde se escribe el log.
 * @param initial Estado inicial de la memoria (estructura MemoryStatus).
 * @param final   Estado final de la memoria (estructura MemoryStatus).
 */
void escribirTabla(std::ofstream& logFile, const MemoryStatus& initial, const MemoryStatus& final)
{
    /// Definir borde superior/inferior de la tabla
    const std::string border = "+-------------------+-------------+-------------+-------------+";

    /// Ancho de la columna "Cambio"
    const int cambioWidth = 11;

    /// Calcular diferencias entre estado inicial y final
    long long deltaMB = (long long)final.freeMB - (long long)initial.freeMB; /// Diferencia en MB libres
    double deltaPct   = final.percent - initial.percent;                     /// Diferencia porcentual

    /// Formatear diferencias con flechas ↑ ↓
    std::string deltaMBStr  = FormatDelta((double)deltaMB, " MB");
    std::string deltaPctStr = FormatDeltaPct(deltaPct);

    /// Encabezado de la tabla
    logFile << "\n" << border << "\n";
    logFile << "|                   |   Inicial   |    Final    |   Cambio    |\n";
    logFile << border << "\n";

    /// Fila: RAM Total (no se calcula cambio, se muestra "-")
    logFile << "| RAM Total (MB)    | " << std::setw(11) << initial.totalMB
            << " | " << std::setw(11) << final.totalMB
            << " | " << RightCell("-", cambioWidth) << " |\n";

    /// Fila: RAM Libre (MB) con cambio calculado
    logFile << "| RAM Libre (MB)    | " << std::setw(11) << initial.freeMB
            << " | " << std::setw(11) << final.freeMB
            << " | " << RightCell(deltaMBStr, cambioWidth) << " |\n";

    /// Fila: % Usada con cambio porcentual
    logFile << "| % Usada           | " << std::setw(11) << (std::to_string((int)initial.percent) + "%")
            << " | " << std::setw(11) << (std::to_string((int)final.percent) + "%")
            << " | " << RightCell(deltaPctStr, cambioWidth) << " |\n";

    /// Cierre de la tabla
    logFile << border << "\n";
}

/**
 * @brief Escribe un resumen ejecutivo sobre el cambio en el uso de RAM.
 *
 * Compara el estado inicial y final de la memoria, calculando:
 * - Diferencia en MB de RAM libre.
 * - Diferencia porcentual de uso de RAM.
 *
 * Según los resultados, genera un mensaje descriptivo:
 * - Sin cambios: si no hubo variación en MB ni en porcentaje.
 * - Subida: si la RAM usada aumentó (menos MB libres o mayor %).
 * - Bajada: si la RAM usada disminuyó (más MB libres o menor %).
 *
 * Finalmente, escribe una línea de cierre con guiones para separar
 * visualmente el bloque en el log.
 *
 * @param logFile Stream de salida (ej. ofstream) donde se escribe el log.
 * @param initial Estado inicial de la memoria (estructura MemoryStatus).
 * @param final   Estado final de la memoria (estructura MemoryStatus).
 */
void escribirResumen(std::ofstream& logFile, const MemoryStatus& initial, const MemoryStatus& final)
{
    /// Calcular diferencias entre estado inicial y final
    double deltaPct = final.percent - initial.percent;              /// Diferencia porcentual
    long long deltaMB = (long long)final.freeMB - (long long)initial.freeMB; /// Diferencia en MB libres

    /// Ancho del encabezado para la línea de cierre
    const int anchoEncabezado = 63;

    /// Configurar formato numérico: 2 decimales fijos
    logFile << std::fixed << std::setprecision(2);

    /// Evaluar casos según las diferencias calculadas
    if (deltaMB == 0 && deltaPct == 0.0)
    {
        /// Caso sin cambios
        logFile << u8"📊 Resumen: RAM usada se mantuvo en "
                << initial.percent << "% (sin cambios)\n";
    }
    else if (deltaMB < 0 || deltaPct > 0.0)
    {
        /// Caso de aumento en uso de RAM
        logFile << u8"📊 Resumen: RAM usada subió de "
                << initial.percent << "% → " << final.percent
                << "% (↓" << std::llabs(deltaMB) << " MB; ↑" << deltaPct << "%)\n";
    }
    else
    {
        /// Caso de disminución en uso de RAM
        logFile << u8"📊 Resumen: RAM usada bajó de "
                << initial.percent << "% → " << final.percent
                << "% (↑" << deltaMB << " MB; ↓" << -deltaPct << "%)\n";
    }

    /// Línea final de cierre para separar el bloque
    logFile << std::string(anchoEncabezado, '-') << "\n";
}

/**
 * @brief Escribe en el log el detalle de la próxima corrida del servicio.
 *
 * Calcula la hora estimada de la próxima ejecución sumando el intervalo
 * configurado (en milisegundos) al tiempo actual. El intervalo se obtiene
 * dinámicamente desde el archivo INI mediante LeerIntervalo().
 *
 * Genera un bloque de reporte con:
 * - Línea centrada indicando el intervalo de ejecución en formato HH:MM:SS.
 * - Línea centrada con la hora estimada de la próxima corrida.
 * - Línea final de cierre con guiones.
 *
 * @param logFile Stream de salida (ej. ofstream) donde se escribe el log.
 * @param nowTime Hora actual del sistema (SYSTEMTIME).
 *
 * @note Si el INI no define el valor o es inválido, LeerIntervalo() retorna
 *       un default seguro de 30 segundos (30 000 ms).
 */
void escribirProximaCorrida(std::ofstream& logFile, const SYSTEMTIME& nowTime)
{
    /// @brief Resolver la ruta del INI desde ubicación estándar
    std::wstring rutaINI = ObtenerRutaINI();

    /// @brief Leer intervalo dinámico en ms desde el INI
    int intervaloMs = LeerIntervalo(rutaINI);

    SYSTEMTIME nextTime = nowTime;
    FILETIME ft;
    SystemTimeToFileTime(&nextTime, &ft);

    ULARGE_INTEGER uli;
    uli.LowPart  = ft.dwLowDateTime;
    uli.HighPart = ft.dwHighDateTime;

    /// Factor de conversión: 1 segundo = 10,000,000 ticks de 100 ns
    const unsigned long long TICKS_PER_SECOND = 10000000ULL;

    /// Convertir intervalo de ms → segundos
    unsigned int intervaloSegundos = intervaloMs / 1000;

    /// Aplicar al cálculo: sumar intervalo en ticks
    uli.QuadPart += intervaloSegundos * TICKS_PER_SECOND;

    ft.dwLowDateTime  = uli.LowPart;
    ft.dwHighDateTime = uli.HighPart;
    FileTimeToSystemTime(&ft, &nextTime);

    /// Ancho del encabezado para centrado
    const int anchoEncabezado = 63;

    /// Calcular horas, minutos y segundos
    int horas   = intervaloSegundos / 3600;
    int minutos = (intervaloSegundos % 3600) / 60;
    int segundos = intervaloSegundos % 60;

    /// Línea centrada con detalle del intervalo (formato humano HH:MM:SS)
    std::ostringstream lineaIntervalo;
    lineaIntervalo << "Intervalo de ejecución configurado: "
                   << std::setw(2) << std::setfill('0') << horas << ":"
                   << std::setw(2) << std::setfill('0') << minutos << ":"
                   << std::setw(2) << std::setfill('0') << segundos;
    logFile << centrarTexto(lineaIntervalo.str(), anchoEncabezado) << "\n";

    /// Línea adicional técnica con equivalencias en texto natural
    std::ostringstream ossDetalle;

    ossDetalle << "(Equivalente a ";
    bool primero = true;

    if (horas > 0)
    {
        ossDetalle << horas << (horas == 1 ? " hora" : " horas");
        primero = false;
    }
    if (minutos > 0)
    {
        if (!primero) ossDetalle << ", ";
        ossDetalle << minutos << (minutos == 1 ? " minuto" : " minutos");
        primero = false;
    }
    if (segundos > 0 || (horas == 0 && minutos == 0))
    {
        if (!primero) ossDetalle << ", ";
        ossDetalle << segundos << (segundos == 1 ? " segundo" : " segundos");
    }
    ossDetalle << " → " << intervaloMs << " ms)";

    std::string lineaDetalle = ossDetalle.str();

    /// @note Si la línea excede el ancho, se escribe sin centrado para evitar padding negativo.
    if (lineaDetalle.size() >= static_cast<size_t>(anchoEncabezado))
    {
        logFile << lineaDetalle << "\n";
    }
    else
    {
        logFile << centrarTexto(lineaDetalle, anchoEncabezado) << "\n";
    }

    /// Línea centrada con detalle de próxima evaluación
    std::ostringstream lineaEvaluacion;
    lineaEvaluacion << u8"🕒 Próxima evaluación programada: "
                    << std::setw(2) << std::setfill('0') << nextTime.wHour << ":"
                    << std::setw(2) << std::setfill('0') << nextTime.wMinute << ":"
                    << std::setw(2) << std::setfill('0') << nextTime.wSecond;
    logFile << centrarTexto(lineaEvaluacion.str(), anchoEncabezado) << "\n";

    /// Nota aclaratoria sobre condición de disparo
    std::string notaCondicion = u8"(La corrida solo se registrará si RAM > 40%)";
    if (notaCondicion.size() >= static_cast<size_t>(anchoEncabezado))
    {
        logFile << notaCondicion << "\n";
    }
    else
    {
        logFile << centrarTexto(notaCondicion, anchoEncabezado) << "\n";
    }

    /// Línea final de cierre reporte
    logFile << std::string(anchoEncabezado, '-') << "\n";
}
