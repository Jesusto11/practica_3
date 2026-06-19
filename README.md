Práctica 3

Integrantes: 

Aaren Asher Juárez Arellano 10442 

Jesús Torres Vargas 10511

1. ¿Qué diferencia existe entre BLOCKED y SUSPENDED?
En el estado BLOCKED, la tarea está esperando que ocurra un evento y el sistema operativo la despierta automáticamente en cuanto ese evento sucede. En el estado SUSPENDED, la tarea está completamente congelada e ignorada por el planificador; la única forma de que vuelva a ejecutarse es que otra parte del código la despierte explícitamente usando la función vTaskResume().

2. ¿Por qué vTaskDelay() coloca una tarea en estado BLOCKED?
Porque al usar vTaskDelay(), le indico al planificador de FreeRTOS que mi tarea no tiene nada útil que procesar durante esa cantidad de tiempo. Al mandarla a estado BLOCKED, la saca de la fila del procesador, cediendo inmediatamente los recursos de la CPU para que otras tareas puedan ejecutarse, evitando desperdiciar tiempo de procesamiento en ciclos vacíos.

3. ¿Qué diferencia existe entre vTaskDelay() y un Software Timer?
vTaskDelay() es una función bloqueante que detiene temporalmente la ejecución secuencial del código dentro de la tarea que la llama. Un Software Timer es un temporizador asíncrono que corre en segundo plano; no bloquea ninguna de mis tareas, sino que ejecuta una función específica de forma automática una vez que el tiempo expira, independientemente de lo que esté haciendo el resto del programa.

4. ¿Qué función cumple el Idle Task?
Es una tarea de prioridad cero que FreeRTOS crea automáticamente al arrancar el planificador. Su función principal es garantizar que el procesador siempre tenga una instrucción válida que ejecutar cuando todas las demás tareas del sistema están en estado BLOCKED o SUSPENDED.

5. ¿Cómo decide FreeRTOS cuál tarea ejecutar cuando varias tienen la misma prioridad?
Porque usa el algoritmo de planificación Round-Robin. Si hay varias tareas listas (Ready) compartiendo exactamente el mismo nivel de prioridad, el planificador le asigna una ventana de tiempo de procesador a cada una de forma equitativa. Así, alterna continuamente entre ellas para que todas avancen sin que ninguna acapare la CPU.

6. ¿Qué ventajas aporta pvParameters?
Me da la capacidad de pasar cualquier tipo de dato o estructura a una tarea justo en el momento de crearla. Esto me permite diseñar una sola función base y crear múltiples instancias de esa misma tarea operando con configuraciones, pines o variables diferentes, permitiendo un reciclaje de código.

7. ¿Qué ventajas aporta TaskHandle_t?
Funciona como un control remoto para cada tarea creada. Gracias al TaskHandle_t, el administrador central puede pausarla, reanudarla, monitorear su estado o eliminarla por completo durante la ejecución.

8. ¿Qué ocurriría si el contador se implementara con variables globales únicamente?
El sistema sufriría de corrupción de datos y condiciones de carrera. Si una tarea lee la variable global para incrementar el contador y es interrumpida a la mitad de la operación por otra tarea que también modifica esa variable, el valor final será impredecible y erróneo.