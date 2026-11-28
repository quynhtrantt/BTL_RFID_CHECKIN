#ifndef APP_SYSTEM_H
#define APP_SYSTEM_H
#include "app_rfid.h"
#define APP_USER_COUNT 8
#define APP_LOG_COUNT 2
#define APP_NAME_SIZE 12
#define APP_PASS_LENGTH 6

typedef struct
{
    RFID_UID_t card;
    char name[APP_NAME_SIZE];
} AppUser_t;

typedef struct
{
    uint8_t uid[5];
    uint8_t uid_size;
    char name[APP_NAME_SIZE];
    uint32_t time, sequence;
} AppLog_t;

typedef enum
{
    APP_RESULT_NONE,
    APP_RESULT_USER_FOUND,
    APP_RESULT_UNSUPPORTED_UID,
    APP_RESULT_UNKNOWN_CARD,
    APP_RESULT_CARD_EXISTS,
    APP_RESULT_RTC_ERROR,
    APP_RESULT_ATTENDANCE_SAVED,
    APP_RESULT_LOG_FAILED,
    APP_RESULT_REGISTERED,
    APP_RESULT_REGISTER_FAILED,
    APP_RESULT_NO_USERS,
    APP_RESULT_WRONG_PASSWORD,
    APP_RESULT_WRONG_DELETE_PASSWORD,
    APP_RESULT_USER_DELETED,
    APP_RESULT_DELETE_FAILED,
    APP_RESULT_PASS_LENGTH,
    APP_RESULT_PASS_CHANGED,
    APP_RESULT_PASS_SAVE_FAILED
} AppResult_t;

void App_System_Init(void);
bool App_System_Ready(void);
const char *App_System_ErrorText(void);
void App_System_ResetSession(void);
void App_System_Task(uint32_t activity);
void App_System_SetAdminMode(bool active);
bool App_System_AdminExpired(void);
bool App_System_PrepareAttendance(void);
AppResult_t App_System_CheckAttendance(void);
void App_System_CommitAttendance(void);
void App_System_BeginRegistration(void);
bool App_System_PrepareRegistration(void);
void App_System_ConfirmRegistration(void);
bool App_System_BeginSelection(void);
bool App_System_SelectNext(void);
bool App_System_Authenticate(const char *password);
void App_System_DeleteSelected(const char *password);
void App_System_SavePassword(const char *password);
const char *App_System_Text(uint8_t line);
uint32_t App_System_Delay(void);

void App_System_InitDB(void);
bool App_System_VerifyCard(RFID_UID_t *card);
bool App_System_CardSupported(const RFID_UID_t *card);
int App_System_FindCard(RFID_UID_t *card);
bool App_System_AddCard(RFID_UID_t *card);
void App_System_DeleteCard(int index);
bool App_System_DeleteUser(int index);
bool App_System_GetUser(int index, AppUser_t *user);
int App_System_NextUser(int previous);
bool App_System_CheckPassword(const char *password);
bool App_System_ChangePassword(const char *password);
bool App_System_LogAttendance(const AppUser_t *user, uint32_t time);
bool App_System_ReadLog(unsigned newest_index, AppLog_t *log);



void App_System_FreeRtos(void *pvParameters);
#endif
