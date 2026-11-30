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
#include "event.h"
#include "FreeRTOS.h"
#include "task.h"


static void system_task(void)
{
    App_System_Task(App_Keypad_ActivityCount());
}

tSchedulerTask g_pTaskTable[5] =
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
    		1U,
			0U,
			true
    },
    {App_ControlTask,
    		1U,
			0U,
			true
    }
   /* {App_Command_Task,
    		1U,
			0U,
			false
    }*/
};

uint32_t g_ui32SchedulerNumTasks = sizeof(g_pTaskTable) / sizeof(g_pTaskTable[0]);

tEventEntry g_pEventTable[1] = {0};
uint32_t g_ui32EventNumEvents = 0U;

void App_Init(void)

{
    App_Button_Init();
    App_Keypad_Init();
    App_RFID_Init();
    App_LCD_Init();
    App_System_Init();
    App_Clock_Init();
    scheduler_init(1000U);
    App_ControlInit();
}

void App_Task(void)
{
	App_Button_Init();
	xTaskCreate(App_Button_FreeRtos, "Task button", 1000, NULL, 1, NULL);
	vTaskStartScheduler();
	for( ;; );

}
