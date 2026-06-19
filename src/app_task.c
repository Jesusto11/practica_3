#include "app_task.h"

#include "app_config.h"
#include "system_state.h"
#include "leds.h"
#include "buttons.h"
#include "counter.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"

static const char *TAG = "MANAGER";

static TaskHandle_t h_leds[4];
static TaskHandle_t h_btn_start;
static TaskHandle_t h_btn_dir;
static TaskHandle_t h_btn_speed;
static TaskHandle_t h_counter;
static TaskHandle_t h_manager;

static LedTaskParams_t led_params[4] =
{
    {LED_B0, 0, "LED_BIT0"},
    {LED_B1, 1, "LED_BIT1"},
    {LED_B2, 2, "LED_BIT2"},
    {LED_B3, 3, "LED_BIT3"}
};

static ButtonTaskParams_t btn_start =
{
    BTN_START, "BTN_START", BUTTON_START_PAUSE
};

static ButtonTaskParams_t btn_dir =
{
    BTN_DIR, "BTN_DIR", BUTTON_DIRECTION
};

static ButtonTaskParams_t btn_speed =
{
    BTN_SPEED, "BTN_SPEED", BUTTON_SPEED
};

static const char *state_to_string(eTaskState state)
{
    switch (state)
    {
        case eRunning:
            return "RUNNING";
        case eReady:
            return "READY";
        case eBlocked:
            return "BLOCKED";
        case eSuspended:
            return "SUSPENDED";
        case eDeleted:
            return "DELETED";
        default:
            return "UNKNOWN";
    }
}

static void manager_pause_system(void)
{
    g_system.mode = SYSTEM_PAUSED;

    /* Se suspende la tarea del contador */
    vTaskSuspend(h_counter);

    /* Se suspenden los botones de control para que no alteren parámetros en pausa */
    vTaskSuspend(h_btn_dir);
    vTaskSuspend(h_btn_speed);

    ESP_LOGW(TAG, "Sistema PAUSADO");
}

static void manager_run_system(void)
{
    g_system.mode = SYSTEM_RUNNING;

    /* Reanudamos botones de control */
    vTaskResume(h_btn_dir);
    vTaskResume(h_btn_speed);

    /* Reanudamos la tarea del contador */
    vTaskResume(h_counter);

    ESP_LOGW(TAG, "Sistema RUNNING");
}

static void manager_toggle_direction(void)
{
    /* Cambia de UP a DOWN o viceversa */
    if (g_system.direction == COUNT_UP)
    {
        g_system.direction = COUNT_DOWN;
    }
    else
    {
        g_system.direction = COUNT_UP;
    }

    ESP_LOGI(TAG, "Nueva direccion: %s", g_system.direction == COUNT_UP ? "UP" : "DOWN");
}

static void manager_toggle_speed(void)
{
    /* Cambia de SLOW a FAST o viceversa (Valores definidos en app_config.h) */
    if (g_system.period_ms == SPEED_SLOW_MS)
    {
        g_system.period_ms = SPEED_FAST_MS;
    }
    else
    {
        g_system.period_ms = SPEED_SLOW_MS;
    }

    ESP_LOGI(TAG, "Nueva velocidad: %lu ms", (unsigned long)g_system.period_ms);
}

static void manager_print_states(void)
{
    ESP_LOGI(TAG, "------ ESTADOS ------");
    ESP_LOGI(TAG, "COUNTER: %s", state_to_string(eTaskGetState(h_counter)));
    ESP_LOGI(TAG, "BTN_START: %s", state_to_string(eTaskGetState(h_btn_start)));
    ESP_LOGI(TAG, "BTN_DIR: %s", state_to_string(eTaskGetState(h_btn_dir)));
    ESP_LOGI(TAG, "BTN_SPEED: %s", state_to_string(eTaskGetState(h_btn_speed)));

    for (int i = 0; i < 4; i++)
    {
        ESP_LOGI(TAG, "%s: %s", led_params[i].name, state_to_string(eTaskGetState(h_leds[i])));
    }

    ESP_LOGI(TAG, "Valor=%u | Modo=%s | Direccion=%s | Periodo=%lu ms",
             g_system.value,
             g_system.mode == SYSTEM_RUNNING ? "RUNNING" : "PAUSED",
             g_system.direction == COUNT_UP ? "UP" : "DOWN",
             (unsigned long)g_system.period_ms);
}

static void task_manager(void *pvParameters)
{
    (void)pvParameters;

    TickType_t last_print;
    last_print = xTaskGetTickCount();

    while (1)
    {
        ManagerEvent_t event;

        event = g_system.pending_event;

        if (event != MANAGER_EVENT_NONE)
        {
            /*  limpia la bandera global */
            g_system.pending_event = MANAGER_EVENT_NONE;

            switch (event)
            {
                case MANAGER_EVENT_START_PAUSE:
                    if (g_system.mode == SYSTEM_RUNNING)
                    {
                        manager_pause_system();
                    }
                    else
                    {
                        manager_run_system();
                    }
                    break;

                case MANAGER_EVENT_DIRECTION:
                    if (g_system.mode == SYSTEM_RUNNING)
                    {
                        manager_toggle_direction();
                    }
                    else
                    {
                        ESP_LOGW(TAG, "Direccion ignorada: sistema pausado");
                    }
                    break;

                case MANAGER_EVENT_SPEED:
                    if (g_system.mode == SYSTEM_RUNNING)
                    {
                        manager_toggle_speed();
                    }
                    else
                    {
                        ESP_LOGW(TAG, "Velocidad ignorada: sistema pausado");
                    }
                    break;

                default:
                    break;
            }
        }

        /* imprime en el serial monitor */
        if ((xTaskGetTickCount() - last_print) >= pdMS_TO_TICKS(2000))
        {
            last_print = xTaskGetTickCount();
            manager_print_states();
        }

        
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

void app_tasks_create(void)
{
    /* tareas para controlar los LEDs */
    for (int i = 0; i < 4; i++)
    {
        xTaskCreate(led_task, led_params[i].name, 2048, &led_params[i], 1, &h_leds[i]);
    }

    /* tareas de lectura para los 3 botones */
    xTaskCreate(button_task, btn_start.name, 2048, &btn_start, 2, &h_btn_start);
    xTaskCreate(button_task, btn_dir.name, 2048, &btn_dir, 2, &h_btn_dir);
    xTaskCreate(button_task, btn_speed.name, 2048, &btn_speed, 2, &h_btn_speed);

    /* tarea de control para el contador numérico */
    xTaskCreate(counter_task, "COUNTER", 2048, NULL, 3, &h_counter);

    /*tarea principal del manager con la prioridad más alta */
    xTaskCreate(task_manager, "MANAGER", 2048, NULL, 4, &h_manager);

    /* estado inicial del hardware en pausa al arrancar */
    manager_pause_system();
}