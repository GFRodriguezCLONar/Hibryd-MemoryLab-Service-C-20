/**
 * @file service.cpp
 * @brief Implementación del servicio residente de MemoryLab en Windows.
 *
 * Este archivo contiene la lógica principal para ejecutar MemoryLab como
 * servicio de Windows. El servicio:
 * - Monitorea periódicamente el uso de memoria.
 * - Dispara el motor principal (RunMemoryLab) si el porcentaje supera el umbral configurado.
 * - Se ejecuta de forma invisible, sin depender de Task Scheduler.
 * - Está diseñado para ser modular y audit-ready.
 *
 * @author Gabriel
 * @date 23/12/2025
 */

#include <windows.h>
#include "memoria.h"
#include "utils.h"

// Declaración del motor principal de MemoryLab (definido en main.cpp)
int RunMemoryLab();

// -------------------------------------------------------------
// Variables globales del servicio
// -------------------------------------------------------------

/**
 * @brief Estado actual del servicio.
 */
SERVICE_STATUS g_ServiceStatus = {0};

/**
 * @brief Handle para reportar estado al Service Control Manager (SCM).
 */
SERVICE_STATUS_HANDLE g_StatusHandle = nullptr;

/**
 * @brief Evento para detener el servicio de forma ordenada.
 */
HANDLE g_ServiceStopEvent = nullptr;

// -------------------------------------------------------------
// Handler de control del servicio
// -------------------------------------------------------------

/**
 * @brief Handler invocado automáticamente por el Service Control Manager (SCM).
 *
 * Esta función recibe comandos de control enviados al servicio MemoryLabService,
 * como STOP, PAUSE o CONTINUE. Se encarga de actualizar el estado del servicio
 * y señalar eventos para que el bucle principal actúe.
 *
 * @param CtrlCode Código de control recibido desde el SCM.
 *        Ejemplos: SERVICE_CONTROL_STOP, SERVICE_CONTROL_PAUSE, SERVICE_CONTROL_CONTINUE.
 *
 * @note Este handler debe ser lo más liviano posible:
 *       - Actualiza el estado del servicio.
 *       - Señala eventos para que el bucle principal actúe.
 *       - No debe ejecutar lógica pesada directamente.
 */
void WINAPI ServiceCtrlHandler(DWORD CtrlCode)
{
    switch (CtrlCode)
    {
        case SERVICE_CONTROL_STOP:
        {
            // Validar que el servicio esté en estado RUNNING antes de aceptar STOP
            if (g_ServiceStatus.dwCurrentState != SERVICE_RUNNING)
                return;

            // Cambiar estado a "STOP_PENDING" y reportar al SCM
            g_ServiceStatus.dwCurrentState = SERVICE_STOP_PENDING;
            SetServiceStatus(g_StatusHandle, &g_ServiceStatus);

            // Señalar el evento de stop para que el bucle principal termine ordenadamente
            SetEvent(g_ServiceStopEvent);
            break;
        }

        // @note Se pueden manejar otros códigos de control aquí si se desea:
        // case SERVICE_CONTROL_PAUSE:
        // case SERVICE_CONTROL_CONTINUE:
        // case SERVICE_CONTROL_SHUTDOWN:
        //     // lógica adicional
        //     break;

        default:
            break;
    }
}

// -------------------------------------------------------------
// Función principal del servicio (ServiceMain)
// -------------------------------------------------------------

/**
 * @brief Punto de entrada invocado por el Service Control Manager (SCM).
 *
 * Esta función inicializa el servicio MemoryLabService, configura su estado,
 * lee parámetros desde archivo INI y ejecuta el bucle residente que monitorea
 * periódicamente el uso de memoria.
 *
 * @param dwArgc   Número de argumentos pasados al servicio.
 * @param lpszArgv Lista de argumentos (tipo LPTSTR*).
 *                 Se adapta automáticamente:
 *                 - Con UNICODE → LPWSTR*
 *                 - Sin UNICODE → LPSTR*
 *
 * @note Esta firma con LPTSTR* asegura compatibilidad ANSI/Unicode.
 *       No se debe fijar a LPSTR* ni LPWSTR* directamente para evitar conflictos.
 */
void WINAPI ServiceMain(DWORD dwArgc, LPTSTR *lpszArgv)
{
    // Registrar handler de control para recibir eventos del SCM (STOP, PAUSE, CONTINUE, etc.)
    g_StatusHandle = RegisterServiceCtrlHandler(TEXT("MemoryLabService"), ServiceCtrlHandler);
    if (!g_StatusHandle) return;

    // Inicializar estado del servicio como "pendiente de inicio"
    g_ServiceStatus.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
    g_ServiceStatus.dwCurrentState = SERVICE_START_PENDING;
    SetServiceStatus(g_StatusHandle, &g_ServiceStatus);

    // Crear evento de sincronización para señal de stop
    g_ServiceStopEvent = CreateEvent(nullptr, TRUE, FALSE, nullptr);

    // Reportar estado como "RUNNING" y aceptar control de STOP
    g_ServiceStatus.dwControlsAccepted = SERVICE_ACCEPT_STOP;
    g_ServiceStatus.dwCurrentState = SERVICE_RUNNING;
    SetServiceStatus(g_StatusHandle, &g_ServiceStatus);

    // -------------------------------------------------------------
    // Configuración dinámica desde archivo INI
    // -------------------------------------------------------------

    /// @brief Resolver la ruta del INI desde la ubicación estándar de configuración.
    std::wstring rutaINI = ObtenerRutaINI();

    /// @brief Leer intervalo de espera (ms) desde el INI, usando formato HH:MM:SS o default seguro.
    const int intervaloMs = LeerIntervalo(rutaINI);

    /// @brief Leer porcentaje de RAM ocupada para disparar la limpieza.
    const int porcentajeUmbral = LeerPorcentajeEjecucion(rutaINI);

    // -------------------------------------------------------------
    // Bucle principal del servicio
    // -------------------------------------------------------------
    // - Espera hasta el intervalo definido en el INI o hasta que llegue el evento de stop.
    // - Si expira el timeout, evalúa el estado de memoria y dispara RunMemoryLab() si corresponde.
    while (WaitForSingleObject(g_ServiceStopEvent, intervaloMs) != WAIT_OBJECT_0)
    {
        MemoryStatus status = GetMemoryStatus();

        if (status.percent >= porcentajeUmbral)
        {
            RunMemoryLab(); ///< Ejecuta el motor principal de limpieza
        }
    }

    // Reportar estado como "STOPPED" al salir del bucle
    g_ServiceStatus.dwCurrentState = SERVICE_STOPPED;
    SetServiceStatus(g_StatusHandle, &g_ServiceStatus);
}
