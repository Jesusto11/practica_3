#include "system_state.h"
#include "app_task.h"

void app_main(void)
{
    /* 1. Inicializamos las variables globales, la velocidad y el estado del sistema */
    system_state_init();
    
    /* 2. Creamos y arrancamos todas las tareas de FreeRTOS (LEDs, botones, contador y manager) */
    app_tasks_create();
}