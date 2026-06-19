#include "system_state.h"
#include "app_config.h"

SystemState_t g_system;

void system_state_init(void)
{
    /* 1. Establecer el valor de value a cero */
    g_system.value = 0;
    
    /* 2. Establecer periodo_ms a una velocidad (ej. 1000 ms = 1 segundo) */
    g_system.period_ms = 1000;
    
    /* 3. Establecer dirección (por defecto hacia arriba) */
    g_system.direction = COUNT_UP;
    
    /* 4. Establecer modo (por seguridad, suele ser mejor iniciar pausado) */
    g_system.mode = SYSTEM_PAUSED;
    
    /* 5. Establecer el estado del manager (sin eventos pendientes al inicio) */
    g_system.pending_event = MANAGER_EVENT_NONE;
}