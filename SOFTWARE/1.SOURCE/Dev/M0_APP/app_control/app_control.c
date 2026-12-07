#include "app_control.h"
#include "app_system.h"
#include "app_rfid.h"
#include "app_lcd.h"
#include "app_clock.h"
#include "app_keypad.h"
#include "app_button.h"
#include "app_doorlock.h"
#include "app_network.h"
#include <stddef.h>
#include "FreeRTOS.h"
#include "task.h"

typedef enum
{
    STATE_IDLE,
    STATE_CHECKING,
    STATE_SHOW_USER,
    STATE_RESULT,
    STATE_STORAGE_ERROR,
    STATE_RFID_ERROR,
    STATE_MENU,
    STATE_AUTH,
    STATE_REGISTER_SCAN,
    STATE_REGISTER_CONFIRM,
    STATE_DELETE_SELECT,
    STATE_DELETE_AUTH,
    STATE_NEW_PASSWORD
} AppState_t;

typedef enum
{
    ACTION_REGISTER,
    ACTION_DELETE,
    ACTION_PASSWORD
} AdminAction_t;

static AppState_t state;
static AdminAction_t action;
static uint32_t timer;
static uint32_t result_ms;
static uint32_t scan_seconds;
static bool scan_clock_valid;

static void publish_scan(AppResult_t result)
{
    const RFID_UID_t *card = App_RFID_GetCard();
    if (card == NULL) return;
    NetworkScanResult_t outcome = NETWORK_SCAN_UNKNOWN;
    if (result == APP_RESULT_USER_FOUND) outcome = NETWORK_SCAN_ACCEPTED;
    else if (result == APP_RESULT_UNSUPPORTED_UID) outcome = NETWORK_SCAN_UNSUPPORTED;
    else if (result == APP_RESULT_RTC_ERROR) outcome = NETWORK_SCAN_RTC_ERROR;
    App_Network_QueueScan(card->uid, card->size,
        result == APP_RESULT_USER_FOUND ? App_System_Text(0) : NULL,
        outcome, scan_seconds, scan_clock_valid);
}

static void enter(AppState_t next)
{
    state = next;
    timer = App_Clock_Millis();
    bool is_admin_state = next >= STATE_MENU;
    App_System_SetAdminMode(is_admin_state);
    App_Keypad_ClearEvents();
}

static bool elapsed(uint32_t ms)
{
    return App_Clock_Elapsed(timer, ms);
}

static void idle(void)
{
    App_System_ResetSession();
    App_Keypad_ClearPassword();
    action = ACTION_REGISTER;
    if (!App_RFID_Ready())
    {
        UI_ShowMessage("Loi RC522", App_RFID_ErrorText());
        enter(STATE_RFID_ERROR);
    }
    else if (!App_System_Ready())
    {
        UI_ShowMessage("MCP GPIO PB10/11", App_System_ErrorText());
        enter(STATE_STORAGE_ERROR);
    }
    else
    {
        App_RFID_Start(false);
        UI_ShowMessage("Cho quet the", "*:Menu admin");
        enter(STATE_IDLE);
    }
}

static void result(void)
{
    App_RFID_Stop();
    App_Keypad_ClearPassword();
    UI_ShowMessage(App_System_Text(0), App_System_Text(1));
    result_ms = App_System_Delay();
    enter(STATE_RESULT);
}

static void auth(AppState_t next)
{
    App_Keypad_BeginPassword(APP_PASS_LENGTH);
    UI_ShowMessage("Nhap pass hien tai", NULL);
    enter(next);
}

void App_ControlInit(void)
{
    idle();
}

static bool state_ready(void)
{
    if (state == STATE_RFID_ERROR)
    {
        return true;
    }
    if (!App_RFID_Ready())
    {
        idle();
        return false;
    }

    if (state != STATE_STORAGE_ERROR && !App_System_Ready())
    {
        idle();
        return false;
    }

    if (App_System_AdminExpired())
    {
        idle();
        return false;
    }
    return true;
}

static void State_StorageError(void)
{
    if ((App_Keypad_GetKey() == '#'))
    {
        App_System_Init();
        if (App_System_Ready())
        {
            App_Clock_Init();
        }
        idle();
    }
}

static void State_RfidError(void)
{
    if ((App_Keypad_GetKey() == '#'))
    {
        App_RFID_Init();
        idle();
    }
}

static void State_Idle(void)
{
    if ((App_Keypad_GetKey() == '*'))
    {
        App_RFID_Stop();
        UI_ShowMessage("BT1:Dang ky moi", "BT2:Xoa #:Pass");
        enter(STATE_MENU);
    }
    else if (App_RFID_HasNewCard())
    {
        bool prepared = App_System_PrepareAttendance();
        scan_clock_valid = App_Clock_Get(&scan_seconds);
        if (prepared)
        {
            UI_ShowMessage("Dang kiem tra...", NULL);
            enter(STATE_CHECKING);
        }
        else
        {
            publish_scan(APP_RESULT_UNSUPPORTED_UID);
            result();
        }
    }
}

static void State_Checking(void)
{
    if (!elapsed(300U))
    {
        return;
    }
    AppResult_t checked = App_System_CheckAttendance();
    publish_scan(checked);
    if (checked == APP_RESULT_USER_FOUND)
    {
    	App_DoorLock_Open();

        UI_ShowMessage(App_System_Text(0), App_System_Text(1));
        enter(STATE_SHOW_USER);
    }
    else
    {
        result();
    }
}

static void State_ShowUser(void)
{
    if (elapsed(5000U))
    {
        App_System_CommitAttendance();
        result();
    }
}

static void State_Result(void)
{
    if (elapsed(result_ms))
    {
        idle();
    }
}

static void State_Menu(void)
{
    if (App_Button_IsPressed())
    {
        action = ACTION_REGISTER;
    }
    else if (App_Button2_IsPressed())
    {
        action = ACTION_DELETE;
    }
    else if ((App_Keypad_GetKey() == '#'))
    {
        action = ACTION_PASSWORD;
    }
    else
    {
        return;
    }
    auth(STATE_AUTH);
}

static void State_Auth(void)
{
    AppPasswordStatus_t status = App_Keypad_PasswordTask();
    UI_UpdateLine(1, App_Keypad_PasswordDisplay());
    if (status == APP_PASSWORD_WAITING)
    {
        return;
    }
    if (!App_System_Authenticate(App_Keypad_PasswordValue()))
    {
        result();
        return;
    }
    App_Keypad_ClearPassword();
    switch (action)
    {
    case ACTION_REGISTER:
        App_System_BeginRegistration();
        UI_ShowMessage("Quet the moi", "Quet the o RC522");
        enter(STATE_REGISTER_SCAN);
        break;
    case ACTION_DELETE:
        if (App_System_BeginSelection())
        {
            UI_ShowMessage(App_System_Text(0), App_System_Text(1));
            enter(STATE_DELETE_SELECT);
        }
        else
        {
            result();
        }
        break;
    case ACTION_PASSWORD:
        App_Keypad_BeginPassword(APP_PASS_LENGTH);
        UI_ShowMessage("Pass moi: 6 so", NULL);
        enter(STATE_NEW_PASSWORD);
        break;
    }
}

static void State_RegisterScan(void)
{
    if (!App_RFID_HasNewCard())
    {
        return;
    }
    if (App_System_PrepareRegistration())
    {
        UI_ShowMessage(App_System_Text(0), App_System_Text(1));
        enter(STATE_REGISTER_CONFIRM);
    }
    else
    {
        result();
    }
}

static void State_RegisterConfirm(void)
{
    if (App_Button_IsPressed())
    {
        App_System_ConfirmRegistration();
        result();
    }
}

static void State_DeleteSelect(void)
{
    if ((App_Keypad_GetKey() == '*'))
    {
        auth(STATE_DELETE_AUTH);
    }
    else if (App_Button2_IsPressed())
    {
        if (App_System_SelectNext())
        {
            UI_ShowMessage(App_System_Text(0), App_System_Text(1));
            enter(STATE_DELETE_SELECT);
        }
        else
        {
            result();
        }
    }
}

static void State_DeleteAuth(void)
{
    AppPasswordStatus_t status = App_Keypad_PasswordTask();
    UI_UpdateLine(1, App_Keypad_PasswordDisplay());
    if (status != APP_PASSWORD_WAITING)
    {
        App_System_DeleteSelected(App_Keypad_PasswordValue());
        result();
    }
}

static void State_NewPassword(void)
{
    AppPasswordStatus_t status = App_Keypad_PasswordTask();
    UI_UpdateLine(1, App_Keypad_PasswordDisplay());
    if (status != APP_PASSWORD_WAITING)
    {
        App_System_SavePassword(App_Keypad_PasswordValue());
        result();
    }
}



void App_Control_FreeRtos(void *pvParameters)
{
	  (void)pvParameters;

	    for (;;)
	    {
	        App_ControlTask();

	        vTaskDelay(10);
	    }
}

void App_ControlTask(void)
{
    if (!state_ready())
    {
        return;
    }

    switch (state)
    {
    case STATE_STORAGE_ERROR:
        State_StorageError();
        break;
    case STATE_RFID_ERROR:
        State_RfidError();
        break;
    case STATE_IDLE:
        State_Idle();
        break;
    case STATE_CHECKING:
        State_Checking();
        break;
    case STATE_SHOW_USER:
        State_ShowUser();
        break;
    case STATE_RESULT:
        State_Result();
        break;
    case STATE_MENU:
        State_Menu();
        break;
    case STATE_AUTH:
        State_Auth();
        break;
    case STATE_REGISTER_SCAN:
        State_RegisterScan();
        break;
    case STATE_REGISTER_CONFIRM:
        State_RegisterConfirm();
        break;
    case STATE_DELETE_SELECT:
        State_DeleteSelect();
        break;
    case STATE_DELETE_AUTH:
        State_DeleteAuth();
        break;
    case STATE_NEW_PASSWORD:
        State_NewPassword();
        break;
    default:
        idle();
        break;
    }
}
