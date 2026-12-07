#include "app_main.h"
#include "app_control.h"
#include "app_button.h"
#include "app_keypad.h"
#include "app_rfid.h"
#include "app_lcd.h"
#include "app_system.h"
#include "app_clock.h"
#include "app_command.h"
#include "scheduler.h"
#include "app_doorlock.h"
#include "app_network.h"
#include "event.h"
#include "FreeRTOS.h"
#include "task.h"




static void system_task(void)
{
    App_System_Task(App_Keypad_ActivityCount());
}


void App_System_FreeRtos(void *pvParameters)
{
	  (void)pvParameters;

	    for (;;)
	    {
	    	system_task();

	        vTaskDelay(10);
	    }
}


tSchedulerTask g_pTaskTable[6] =
{
    {App_Button_Task,
    		10U,
			0U,
			true
    },
    {App_Keypad_Task,
    		10U,
			0U,
			true
    },
    {App_RFID_Task,
    		100U,
			0U,
			true
    },
    {system_task,
    		10U,
			0U,
			true
    },
    {App_ControlTask,
    		10U,
			0U,
			true
    },
    {App_Command_Task,
    		1U,
			0U,
			false
    }
};

uint32_t g_ui32SchedulerNumTasks = sizeof(g_pTaskTable) / sizeof(g_pTaskTable[0]);

tEventEntry g_pEventTable[1] = {0};
uint32_t g_ui32EventNumEvents = 0U;

void App_Init(void)

{
    App_Button_Init();
    App_Keypad_Init();
    App_LCD_Init();
    App_RFID_Init();

    App_System_Init();
    App_Clock_Init();
    //scheduler_init(1000U);
    App_ControlInit();
    App_Command_Init();
    configASSERT(App_DoorLock_Init(BSP_LED_Lock_Set));
    configASSERT(App_Network_Init());
}

void App_Task(void)
{
	App_Init();
	BaseType_t ret;
	ret = xTaskCreate(App_Button_FreeRtos, "Task button", configMINIMAL_STACK_SIZE, NULL, 1, NULL);
	configASSERT(ret == pdPASS);
	ret = xTaskCreate(App_Keypad_FreeRtos, "Task keypad", configMINIMAL_STACK_SIZE, NULL, 1, NULL);
	configASSERT(ret == pdPASS);
	ret = xTaskCreate(App_RFID_FreeRtos, "Task rfid", configMINIMAL_STACK_SIZE*2, NULL, 1, NULL);
	configASSERT(ret == pdPASS);
	ret = xTaskCreate(App_Control_FreeRtos, "Task Control",configMINIMAL_STACK_SIZE, NULL, 1, NULL);
	configASSERT(ret == pdPASS);
	ret = xTaskCreate(App_System_FreeRtos, "Task system ",configMINIMAL_STACK_SIZE, NULL, 1, NULL);
	configASSERT(ret == pdPASS);
	//ret = xTaskCreate(App_Command_FreeRtos, "Task command ",configMINIMAL_STACK_SIZE, NULL, 1, NULL);

	ret = xTaskCreate(App_Command_FreeRtos, "Task command ",512, NULL, 1, NULL); configASSERT(ret == pdPASS);

	ret = xTaskCreate(App_DoorLock_FreeRtosTask, "Taskdoorlock", configMINIMAL_STACK_SIZE, NULL, 1, NULL);
	configASSERT(ret == pdPASS);
	ret = xTaskCreate(App_Network_FreeRtos, "Network", 384U, NULL, 1, NULL);
	configASSERT(ret == pdPASS);

	vTaskStartScheduler();
	for( ;; );

}
