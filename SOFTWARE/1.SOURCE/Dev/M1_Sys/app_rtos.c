#include "app_rtos.h"
#include "FreeRTOS.h"
#include "task.h"
#include "app_main.h"
#include "app_command.h"

#define SYSTEM_STACK_WORDS 768U
#define HEARTBEAT_STACK_WORDS 128U

static StaticTask_t system_tcb, heartbeat_tcb, idle_tcb;
static StackType_t system_stack[SYSTEM_STACK_WORDS];
static StackType_t heartbeat_stack[HEARTBEAT_STACK_WORDS];
static StackType_t idle_stack[configMINIMAL_STACK_SIZE];
static TaskHandle_t system_handle;

volatile uint32_t rtos_heartbeat;
volatile uint32_t rtos_system_stack_free;
volatile uint32_t rtos_fault_code;
volatile uint32_t rtos_fault_line;
const char *volatile rtos_fault_file;

static void SystemTask(void *argument) {
    (void)argument;
    for (;;)
    {
        App_Task();
        App_Command_Task();
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

static void HeartbeatTask(void *argument) {
    (void)argument;
    for (;;)
    {
        rtos_heartbeat++;
        rtos_system_stack_free = (uint32_t)uxTaskGetStackHighWaterMark(system_handle);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void App_RTOS_AssertFailed(const char *file, uint32_t line) {
    taskDISABLE_INTERRUPTS();
    rtos_fault_code = 1;
    rtos_fault_file = file;
    rtos_fault_line = line;
    for (;;)
    {
    }
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name) {
    (void)task;
    taskDISABLE_INTERRUPTS();
    rtos_fault_code = 2;
    rtos_fault_file = name;
    for (;;)
    {
    }
}

void vApplicationGetIdleTaskMemory(StaticTask_t **tcb, StackType_t **stack,
                                   configSTACK_DEPTH_TYPE *depth) {
    *tcb = &idle_tcb;
    *stack = idle_stack;
    *depth = configMINIMAL_STACK_SIZE;
}

void App_RTOS_Start(void) {
    App_Init();
    (void)App_Command_Init();

    system_handle = xTaskCreateStatic(SystemTask, "System", SYSTEM_STACK_WORDS,
                                      NULL, 2, system_stack, &system_tcb);
    configASSERT(system_handle != NULL);

    TaskHandle_t heartbeat = xTaskCreateStatic(HeartbeatTask, "Heartbeat", HEARTBEAT_STACK_WORDS,
                                               NULL, 1, heartbeat_stack, &heartbeat_tcb);
    configASSERT(heartbeat != NULL);

    vTaskStartScheduler();
    App_RTOS_AssertFailed(__FILE__, __LINE__);
}
