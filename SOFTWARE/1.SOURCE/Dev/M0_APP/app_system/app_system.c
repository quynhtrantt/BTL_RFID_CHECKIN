#include "app_rfid.h"
#include "app_clock.h"
#include "app_system.h"
#include "printf.h"
#include "bsp_eeprom24c04.h"
#include <string.h>

#define ADMIN_TIMEOUT_MS 5000U
#define EEPROM_CAPACITY 128U

typedef struct
{
    uint8_t uid[4];
    char name[APP_NAME_SIZE];
    bool enabled;
} ConfiguredUser_t;

static const ConfiguredUser_t configured_users[] = {
    {{0xA5, 0x25, 0xE5, 0x00}, "Tran Quynh", true},
    {{0x00, 0x00, 0x00, 0x00}, "Tran Quynh", false},
    {{0x00, 0x00, 0x00, 0x00}, "Nguyen thi", false}};

#define USER_NAME_COUNT (sizeof(configured_users) / sizeof(configured_users[0]))
_Static_assert(USER_NAME_COUNT <= APP_USER_COUNT, "Toi da 8 nguoi");

static uint8_t image[EEPROM_CAPACITY], password_bank;
static bool ready;
static const char *storage_error = "Chua khoi tao";

static struct
{
    RFID_UID_t card;
    AppUser_t user;
    bool card_valid;
    bool user_valid;
    bool registration_pending;
    bool admin_active;
    int selected;
    uint32_t scan_time;
    uint32_t activity_started;
    uint32_t activity;
    AppResult_t result;
    char line1[17];
    char line2[17];
    uint32_t result_ms;
} session;

static bool digits(const char *p);
static void user_text(void);
static void set_result(AppResult_t result);

void App_System_Init(void)
{
    App_System_ResetSession();
    App_System_InitDB();
}

bool App_System_Ready(void)
{
    return ready;
}

const char *App_System_ErrorText(void)
{
    return storage_error;
}

void App_System_ResetSession(void)
{
    memset(&session, 0, sizeof(session));
    session.selected = -1;
    App_RFID_Stop();
}

void App_System_SetAdminMode(bool active)
{
    session.admin_active = active;
    session.activity_started = App_Clock_Millis();
}

void App_System_Task(uint32_t activity)
{
    if (session.admin_active && activity != session.activity)
    {
        session.activity_started = App_Clock_Millis();
    }
    session.activity = activity;
}

bool App_System_AdminExpired(void)
{
    return session.admin_active && App_Clock_Elapsed(session.activity_started, ADMIN_TIMEOUT_MS);
}

static bool capture_card(void)
{
    const RFID_UID_t *card = App_RFID_GetCard();
    App_RFID_Stop();
    session.card_valid = false;
    session.user_valid = false;
    if (!card)
    {
        return false;
    }
    session.card = *card;
    session.card_valid = true;
    if (!App_System_CardSupported(&session.card))
    {
        set_result(APP_RESULT_UNSUPPORTED_UID);
        return false;
    }
    return true;
}

bool App_System_PrepareAttendance(void)
{
    return capture_card();
}

AppResult_t App_System_CheckAttendance(void)
{
    session.selected = -1;
    if (!session.card_valid)
    {
        set_result(APP_RESULT_UNKNOWN_CARD);
        return session.result;
    }

    session.selected = App_System_FindCard(&session.card);
    if (session.selected < 0)
    {
        set_result(APP_RESULT_UNKNOWN_CARD);
        return session.result;
    }
    if (!App_System_GetUser(session.selected, &session.user))
    {
        set_result(APP_RESULT_UNKNOWN_CARD);
        return session.result;
    }
    if (!App_Clock_Get(&session.scan_time))
    {
        set_result(APP_RESULT_RTC_ERROR);
        return session.result;
    }

    session.user_valid = true;
    set_result(APP_RESULT_USER_FOUND);
    return session.result;
}

void App_System_CommitAttendance(void)
{
    if (!session.user_valid)
    {
        set_result(APP_RESULT_LOG_FAILED);
        return;
    }

    bool saved = App_System_LogAttendance(&session.user, session.scan_time);
    if (saved)
    {
        set_result(APP_RESULT_ATTENDANCE_SAVED);
    }
    else
    {
        set_result(APP_RESULT_LOG_FAILED);
    }
}

void App_System_BeginRegistration(void)
{
    session.registration_pending = false;
    session.card_valid = false;
    session.user_valid = false;
    App_RFID_Start(true);
}

bool App_System_PrepareRegistration(void)
{
    if (!capture_card())
    {
        return false;
    }
    if (App_System_FindCard(&session.card) >= 0)
    {
        set_result(APP_RESULT_CARD_EXISTS);
        return false;
    }
    memset(&session.user, 0, sizeof(session.user));
    session.user.card = session.card;
    session.user_valid = true;
    session.registration_pending = true;
    user_text();
    return true;
}

void App_System_ConfirmRegistration(void)
{
    if (!session.registration_pending)
    {
        set_result(APP_RESULT_REGISTER_FAILED);
        return;
    }

    bool saved = App_System_AddCard(&session.card);
    session.registration_pending = false;
    if (saved)
    {
        set_result(APP_RESULT_REGISTERED);
    }
    else
    {
        set_result(APP_RESULT_REGISTER_FAILED);
    }
}

bool App_System_BeginSelection(void)
{
    session.selected = -1;
    return App_System_SelectNext();
}

bool App_System_SelectNext(void)
{
    session.selected = App_System_NextUser(session.selected);
    session.user_valid = false;
    if (session.selected >= 0)
    {
        session.user_valid = App_System_GetUser(session.selected, &session.user);
    }
    if (!session.user_valid)
    {
        set_result(APP_RESULT_NO_USERS);
    }
    if (session.user_valid)
    {
        user_text();
    }
    return session.user_valid;
}

bool App_System_Authenticate(const char *password)
{
    if (!App_System_CheckPassword(password))
    {
        set_result(APP_RESULT_WRONG_PASSWORD);
        return false;
    }
    return true;
}

void App_System_DeleteSelected(const char *password)
{
    if (!App_System_CheckPassword(password))
    {
        set_result(APP_RESULT_WRONG_DELETE_PASSWORD);
        return;
    }
    if (session.user_valid && App_System_DeleteUser(session.selected))
    {
        set_result(APP_RESULT_USER_DELETED);
    }
    else
    {
        set_result(APP_RESULT_DELETE_FAILED);
    }
}

void App_System_SavePassword(const char *password)
{
    if (!digits(password))
    {
        set_result(APP_RESULT_PASS_LENGTH);
    }
    else if (App_System_ChangePassword(password))
    {
        set_result(APP_RESULT_PASS_CHANGED);
    }
    else
    {
        set_result(APP_RESULT_PASS_SAVE_FAILED);
    }
}

const char *App_System_Text(uint8_t line)
{
    return line == 0 ? session.line1 : session.line2;
}

uint32_t App_System_Delay(void)
{
    return session.result_ms;
}

#define PASSWORD_RECORD_SIZE 8U
#define PASSWORD_DATA_OFFSET 1U
#define PASSWORD_CRC_OFFSET 7U
#define USER_AREA_OFFSET 16U
#define USER_RECORD_SIZE 7U
#define USER_METADATA_OFFSET 5U
#define USER_CRC_OFFSET 6U
#define USER_UID4_FLAG 0x80U
#define USER_DELETED_FLAG 0x40U
#define USER_NAME_MASK 0x7FU
#define LOG_AREA_OFFSET 72U
#define LOG_RECORD_SIZE 28U
#define LOG_UID_OFFSET 12U
#define LOG_TIME_OFFSET 17U
#define LOG_SEQUENCE_OFFSET 21U
#define LOG_MARKER_OFFSET 25U
#define LOG_CRC_OFFSET 26U
#define LOG_UID4_MARKER 0xA4U
#define LOG_UID5_MARKER 0xA5U


static uint8_t crc8(const uint8_t *p, unsigned n)
{
    uint8_t c = 0xA7;
    while (n--)
    {
        c ^= *p++;
        for (unsigned i = 0; i < 8; i++)
        {
            if (c & 0x80)
            {
                c = (uint8_t)((c << 1) ^ 7);
            }
            else
            {
                c = (uint8_t)(c << 1);
            }
        }
    }
    return c;
}

static uint16_t crc16(const uint8_t *p, unsigned n)
{
    uint16_t c = 0xFFFF;
    while (n--)
    {
        c ^= (uint16_t)*p++ << 8;
        for (unsigned i = 0; i < 8; i++)
        {
            if (c & 0x8000)
            {
                c = (uint16_t)((c << 1) ^ 0x1021);
            }
            else
            {
                c = (uint16_t)(c << 1);
            }
        }
    }
    return c;
}

static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static void set32(uint8_t *p, uint32_t v)
{
    for (unsigned i = 0; i < 4; i++)
    {
        p[i] = (uint8_t)(v >> (8 * i));
    }
}

static bool digits(const char *p)
{
    if (!p || strlen(p) != APP_PASS_LENGTH)
    {
        return false;
    }
    for (unsigned i = 0; i < APP_PASS_LENGTH; i++)
    {
        if (p[i] < '0' || p[i] > '9')
        {
            return false;
        }
    }
    return true;
}

static uint8_t configured_name(const RFID_UID_t *card)
{
    if (!card || card->size != 4)
    {
        return 0;
    }
    for (unsigned i = 0; i < USER_NAME_COUNT; i++)
    {
        if (configured_users[i].enabled && !memcmp(configured_users[i].uid, card->uid, 4))
        {
            return (uint8_t)(i + 1);
        }
    }
    return 0;
}

static bool configured_users_valid(void)
{
    for (unsigned i = 0; i < USER_NAME_COUNT; i++)
    {
        if (!configured_users[i].enabled)
        {
            continue;
        }
        if (!configured_users[i].name[0] || !memchr(configured_users[i].name, 0, APP_NAME_SIZE))
        {
            storage_error = "Ten mau loi";
            return false;
        }
        for (unsigned j = 0; j < i; j++)
        {
            if (configured_users[j].enabled &&
                !memcmp(configured_users[i].uid, configured_users[j].uid, 4))
            {
                storage_error = "UID mau trung";
                return false;
            }
        }
    }
    return true;
}

static bool pass_ok(const uint8_t *p)
{
    for (unsigned i = 1; i <= 6; i++)
    {
        if (p[i] < '0' || p[i] > '9')
        {
            return false;
        }
    }
    return p[PASSWORD_CRC_OFFSET] == crc8(p, PASSWORD_CRC_OFFSET);
}

static bool card_ok(unsigned i)
{
    if (i >= APP_USER_COUNT)
    {
        return false;
    }

    const uint8_t *p = image + USER_AREA_OFFSET + i * USER_RECORD_SIZE;
    uint8_t metadata = p[USER_METADATA_OFFSET];
    if (metadata & USER_DELETED_FLAG)
    {
        return false;
    }
    if ((metadata & USER_NAME_MASK) > USER_NAME_COUNT)
    {
        return false;
    }
    if ((metadata & USER_UID4_FLAG) && p[4] != 0)
    {
        return false;
    }
    return p[USER_CRC_OFFSET] == crc8(p, USER_CRC_OFFSET);
}

static bool log_ok(unsigned i)
{
    if (i >= APP_LOG_COUNT)
    {
        return false;
    }

    const uint8_t *p = image + LOG_AREA_OFFSET + i * LOG_RECORD_SIZE;
    uint8_t marker = p[LOG_MARKER_OFFSET];
    if (marker != LOG_UID4_MARKER && marker != LOG_UID5_MARKER)
    {
        return false;
    }
    if (p[11] != 0)
    {
        return false;
    }

    uint16_t stored_crc = (uint16_t)p[LOG_CRC_OFFSET] |
                          (uint16_t)p[LOG_CRC_OFFSET + 1U] << 8;
    return stored_crc == crc16(p, LOG_CRC_OFFSET);
}

static bool write_record(unsigned addr, const uint8_t *p, unsigned len)
{
    if (!BSP_MCP_WriteEEPROM((uint8_t)addr, p, (uint16_t)len))
    {

        ready = false;
        storage_error = BSP_MCP_ErrorText();
        return false;
    }
    memcpy(image + addr, p, len);
    return true;
}

static bool read_image_stable(void)
{
    if (!BSP_MCP_ReadEEPROM(0, image, sizeof(image)))
    {
        storage_error = BSP_MCP_ErrorText();
        return false;
    }

    uint8_t check[16];
    for (unsigned addr = 0; addr < sizeof(image); addr += sizeof(check))
    {
        if (!BSP_MCP_ReadEEPROM((uint8_t)addr, check, sizeof(check)))
        {
            storage_error = BSP_MCP_ErrorText();
            return false;
        }
        if (memcmp(image + addr, check, sizeof(check)) != 0)
        {
            storage_error = "EEPROM doc khac";
            return false;
        }
    }
    return true;
}

static void load_configured_users_if_empty(void)
{
    for (unsigned addr = USER_AREA_OFFSET; addr < sizeof(image); addr++)
    {
        if (image[addr] != 0xFF)
        {
            return;
        }
    }

    for (unsigned i = 0; i < USER_NAME_COUNT; i++)
    {
        if (!configured_users[i].enabled)
        {
            continue;
        }
        RFID_UID_t card = {.size = 4};
        memcpy(card.uid, configured_users[i].uid, 4);
        if (!App_System_AddCard(&card))
        {
            if (ready)
            {
                storage_error = "Them the mau loi";
            }
            ready = false;
            return;
        }
    }
}

void App_System_InitDB(void)
{
    ready = false;
    if (!configured_users_valid())
    {
        return;
    }
    storage_error = "Khong doc 0x57";
    if (!read_image_stable())
    {
        return;
    }
    if (!BSP_MCP_PrepareEEPROM())
    {
        storage_error = BSP_MCP_ErrorText();
        return;
    }
    bool a = pass_ok(image), b = pass_ok(image + PASSWORD_RECORD_SIZE);
    if (a || b)
    {
        password_bank = 0;
        bool second_password_is_newer = (int8_t)(image[PASSWORD_RECORD_SIZE] - image[0]) > 0;
        if (!a || (b && second_password_is_newer))
        {
            password_bank = 1;
        }
        ready = true;
        storage_error = "OK";
        load_configured_users_if_empty();
        return;
    }

    bool erased = true, zero = true;
    for (unsigned i = 0; i < EEPROM_CAPACITY; i++)
    {
        erased &= image[i] == 0xFF;
        zero &= image[i] == 0;
    }
    storage_error = "Du lieu/pass loi";
    if (!erased && !zero)
    {
        for (unsigned i = 0; i < APP_USER_COUNT; i++)
        {
            if (card_ok(i))
            {
                return;
            }
        }
        for (unsigned i = 0; i < APP_LOG_COUNT; i++)
        {
            if (log_ok(i))
            {
                return;
            }
        }
    }
    storage_error = "Ghi/kiem tra loi";
    memset(image, 0xFF, sizeof(image));
    if (!BSP_MCP_WriteEEPROM(0, image, sizeof(image)))
    {
        storage_error = BSP_MCP_ErrorText();
        return;
    }
    uint8_t p[16];
    for (unsigned bank = 0; bank < 2; bank++)
    {
        uint8_t *record = p + bank * PASSWORD_RECORD_SIZE;
        record[0] = (uint8_t)bank;
        memcpy(record + PASSWORD_DATA_OFFSET, "123456", APP_PASS_LENGTH);
        record[PASSWORD_CRC_OFFSET] = crc8(record, PASSWORD_CRC_OFFSET);
    }
    if (!BSP_MCP_WriteEEPROM(0, p, sizeof(p)))
    {
        storage_error = BSP_MCP_ErrorText();
        return;
    }
    if (!read_image_stable())
    {
        return;
    }
    if (!pass_ok(image) || !pass_ok(image + PASSWORD_RECORD_SIZE))
    {
        storage_error = "Khoi tao pass loi";
        return;
    }
    password_bank = 1;
    ready = true;
    storage_error = "OK";
    load_configured_users_if_empty();
}

bool App_System_CardSupported(const RFID_UID_t *card)
{
    return card && card->size == 4;
}

int App_System_FindCard(RFID_UID_t *card)
{
    if (!ready || !App_System_CardSupported(card))
    {
        return -1;
    }

    for (unsigned i = 0; i < APP_USER_COUNT; i++)
    {
        if (!card_ok(i))
        {
            continue;
        }

        const uint8_t *record = image + USER_AREA_OFFSET + i * USER_RECORD_SIZE;
        uint8_t stored_uid_size = 5U;
        if (record[USER_METADATA_OFFSET] & USER_UID4_FLAG)
        {
            stored_uid_size = 4U;
        }
        if (stored_uid_size != card->size)
        {
            continue;
        }

        bool uid_matches = memcmp(record, card->uid, card->size) == 0;
        if (uid_matches)
        {
            return (int)i;
        }
    }
    return -1;
}

bool App_System_VerifyCard(RFID_UID_t *card)
{
    return App_System_FindCard(card) >= 0;
}

bool App_System_AddCard(RFID_UID_t *card)
{
    if (!ready || !App_System_CardSupported(card))
    {
        return false;
    }
    if (App_System_FindCard(card) >= 0)
    {
        return false;
    }
    for (unsigned i = 0; i < APP_USER_COUNT; i++)
    {
        if (!card_ok(i))
        {
            uint8_t p[USER_RECORD_SIZE] = {0};
            memcpy(p, card->uid, card->size);
            p[USER_METADATA_OFFSET] = USER_UID4_FLAG | configured_name(card);
            p[USER_CRC_OFFSET] = crc8(p, USER_CRC_OFFSET);
            return write_record(USER_AREA_OFFSET + i * USER_RECORD_SIZE, p, sizeof(p));
        }
    }
    return false;
}

bool App_System_DeleteUser(int i)
{
    if (!ready || i < 0 || i >= APP_USER_COUNT || !card_ok((unsigned)i))
    {
        return false;
    }
    uint8_t p[USER_RECORD_SIZE];
    memcpy(p, image + USER_AREA_OFFSET + i * USER_RECORD_SIZE, sizeof(p));
    p[USER_METADATA_OFFSET] |= USER_DELETED_FLAG;
    p[USER_CRC_OFFSET] = crc8(p, USER_CRC_OFFSET);
    return write_record(USER_AREA_OFFSET + i * USER_RECORD_SIZE, p, sizeof(p));
}

void App_System_DeleteCard(int i)
{
    (void)App_System_DeleteUser(i);
}

bool App_System_GetUser(int i, AppUser_t *u)
{
    if (!ready || !u || i < 0 || i >= APP_USER_COUNT || !card_ok((unsigned)i))
    {
        return false;
    }
    uint8_t metadata = image[USER_AREA_OFFSET + i * USER_RECORD_SIZE + USER_METADATA_OFFSET];
    memset(&u->card, 0, sizeof(u->card));
    u->card.size = 5;
    if (metadata & USER_UID4_FLAG)
    {
        u->card.size = 4;
    }
    memcpy(u->card.uid, image + USER_AREA_OFFSET + i * USER_RECORD_SIZE, u->card.size);
    uint8_t name_id = metadata & USER_NAME_MASK;
    if (!name_id)
    {
        name_id = configured_name(&u->card);
    }
    memset(u->name, 0, sizeof(u->name));
    if (name_id)
    {
        memcpy(u->name, configured_users[name_id - 1].name, APP_NAME_SIZE - 1);
    }
    return true;
}

int App_System_NextUser(int previous)
{
    if (!ready)
    {
        return -1;
    }
    for (int n = 1; n <= APP_USER_COUNT; n++)
    {
        int i = (previous + n) % APP_USER_COUNT;
        if (i >= 0 && card_ok((unsigned)i))
        {
            return i;
        }
    }
    return -1;
}

bool App_System_CheckPassword(const char *p)
{
    if (!ready)
    {
        return false;
    }
    if (!digits(p))
    {
        return false;
    }

    const uint8_t *record = image + password_bank * PASSWORD_RECORD_SIZE;
    return memcmp(p, record + PASSWORD_DATA_OFFSET, APP_PASS_LENGTH) == 0;
}

bool App_System_ChangePassword(const char *p)
{
    if (!ready || !digits(p))
    {
        return false;
    }
    unsigned target = 1 - password_bank;
    uint8_t rec[PASSWORD_RECORD_SIZE];
    rec[0] = image[password_bank * PASSWORD_RECORD_SIZE] + 1;
    memcpy(rec + PASSWORD_DATA_OFFSET, p, APP_PASS_LENGTH);
    rec[PASSWORD_CRC_OFFSET] = crc8(rec, PASSWORD_CRC_OFFSET);
    if (!write_record(target * PASSWORD_RECORD_SIZE, rec, sizeof(rec)))
    {
        return false;
    }
    password_bank = (uint8_t)target;
    return true;
}

static unsigned latest_log(bool first_log_valid, bool second_log_valid)
{
    if (!first_log_valid)
    {
        return 1;
    }
    if (!second_log_valid)
    {
        return 0;
    }

    const uint8_t *first_log = image + LOG_AREA_OFFSET;
    const uint8_t *second_log = first_log + LOG_RECORD_SIZE;
    uint32_t first_sequence = get32(first_log + LOG_SEQUENCE_OFFSET);
    uint32_t second_sequence = get32(second_log + LOG_SEQUENCE_OFFSET);
    if ((int32_t)(second_sequence - first_sequence) > 0)
    {
        return 1;
    }
    return 0;
}

bool App_System_LogAttendance(const AppUser_t *u, uint32_t time)
{
    if (!ready || !u || !App_System_CardSupported(&u->card))
    {
        return false;
    }
    RFID_UID_t card = u->card;
    if (App_System_FindCard(&card) < 0)
    {
        return false;
    }
    bool a = log_ok(0), b = log_ok(1);
    unsigned target;
    uint32_t sequence;
    if (!a && !b)
    {
        target = 0;
        sequence = 1;
    }
    else
    {
        unsigned latest = latest_log(a, b);
        const uint8_t *latest_record = image + LOG_AREA_OFFSET + latest * LOG_RECORD_SIZE;
        sequence = get32(latest_record + LOG_SEQUENCE_OFFSET) + 1U;

        if (!a)
        {
            target = 0;
        }
        else if (!b)
        {
            target = 1;
        }
        else
        {
            target = 1U - latest;
        }
    }
    uint8_t rec[LOG_RECORD_SIZE] = {0};
    memcpy(rec, u->name, APP_NAME_SIZE - 1);
    memcpy(rec + LOG_UID_OFFSET, u->card.uid, u->card.size);
    set32(rec + LOG_TIME_OFFSET, time);
    set32(rec + LOG_SEQUENCE_OFFSET, sequence);
    uint8_t marker = u->card.size == 4 ? LOG_UID4_MARKER : LOG_UID5_MARKER;
    rec[LOG_MARKER_OFFSET] = marker;
    uint16_t crc = crc16(rec, LOG_CRC_OFFSET);
    rec[LOG_CRC_OFFSET] = (uint8_t)crc;
    rec[LOG_CRC_OFFSET + 1U] = (uint8_t)(crc >> 8);

    uint8_t invalid = 0;
    if (!write_record(LOG_AREA_OFFSET + target * LOG_RECORD_SIZE + LOG_MARKER_OFFSET, &invalid, 1))
    {
        return false;
    }
    rec[LOG_MARKER_OFFSET] = 0;
    if (!write_record(LOG_AREA_OFFSET + target * LOG_RECORD_SIZE, rec, sizeof(rec)))
    {
        return false;
    }
    return write_record(LOG_AREA_OFFSET + target * LOG_RECORD_SIZE + LOG_MARKER_OFFSET, &marker, 1);
}

bool App_System_ReadLog(unsigned n, AppLog_t *log)
{
    if (!ready || !log || n >= APP_LOG_COUNT)
    {
        return false;
    }
    bool a = log_ok(0), b = log_ok(1);
    if (!a && !b)
    {
        return false;
    }
    unsigned i = latest_log(a, b);
    if (n)
    {
        if (!(a && b))
        {
            return false;
        }
        i = 1 - i;
    }
    const uint8_t *p = image + LOG_AREA_OFFSET + i * LOG_RECORD_SIZE;
    memcpy(log->name, p, 12);
    memcpy(log->uid, p + LOG_UID_OFFSET, 5);
    log->uid_size = p[LOG_MARKER_OFFSET] == LOG_UID4_MARKER ? 4 : 5;
    log->time = get32(p + LOG_TIME_OFFSET);
    log->sequence = get32(p + LOG_SEQUENCE_OFFSET);
    return true;
}

static void message(const char *line1, const char *line2, uint32_t ms)
{
    snprintf(session.line1, sizeof(session.line1), "%s", line1 ? line1 : "");
    snprintf(session.line2, sizeof(session.line2), "%s", line2 ? line2 : "");
    session.result_ms = ms;
}

static void card_text(const RFID_UID_t *card, char line[17])
{
    static const char hex[] = "0123456789ABCDEF";
    char uid[21] = {0};
    if (!card || card->size > RFID_UID_MAX_SIZE)
    {
        line[0] = 0;
        return;
    }
    for (unsigned i = 0; i < card->size; i++)
    {
        uid[i * 2] = hex[card->uid[i] >> 4];
        uid[i * 2 + 1] = hex[card->uid[i] & 15U];
    }
    snprintf(line, 17U, "UID:%s", uid);
}

static void user_text(void)
{
    char line[17];
    card_text(&session.user.card, line);
    message(session.user.name[0] ? session.user.name : "The khong ten", line, 0U);
}

static void set_result(AppResult_t result)
{
    char line[17];
    session.result = result;
    switch (result)
    {
    case APP_RESULT_USER_FOUND:
        user_text();
        break;
    case APP_RESULT_UNSUPPORTED_UID:
        message("UID chua ho tro", "Can the UID 4B", 3000U);
        break;
    case APP_RESULT_UNKNOWN_CARD:
        card_text(&session.card, line);
        message("The chua dang ky", line, 3000U);
        break;
    case APP_RESULT_CARD_EXISTS:
        message("The da dang ky", NULL, 1500U);
        break;
    case APP_RESULT_RTC_ERROR:
        message("Loi gio RTC", "Khong luu diem danh", 2000U);
        break;
    case APP_RESULT_ATTENDANCE_SAVED:
        App_Clock_Format(session.scan_time, line);
        message("Quet thanh cong", line, 5000U);
        break;
    case APP_RESULT_LOG_FAILED:
        message("Luu that bai", "Kiem tra EEPROM", 2000U);
        break;
    case APP_RESULT_REGISTERED:
        message("Dang ky thanh", "cong!", 2000U);
        break;
    case APP_RESULT_REGISTER_FAILED:
        message("Khong them duoc", "Bo nho day/loi", 2000U);
        break;
    case APP_RESULT_NO_USERS:
        message("Khong co the", NULL, 1500U);
        break;
    case APP_RESULT_WRONG_PASSWORD:
        message("Sai mat khau", NULL, 1500U);
        break;
    case APP_RESULT_WRONG_DELETE_PASSWORD:
        message("Sai mat khau", "Khong xoa the", 1500U);
        break;
    case APP_RESULT_USER_DELETED:
        message("Xoa thanh cong", NULL, 2000U);
        break;
    case APP_RESULT_DELETE_FAILED:
        message("Xoa that bai", "Kiem tra EEPROM", 2000U);
        break;
    case APP_RESULT_PASS_LENGTH:
        message("Pass can 6 so", "Chua doi pass", 1500U);
        break;
    case APP_RESULT_PASS_CHANGED:
        message("Doi pass thanh", "cong!", 2000U);
        break;
    case APP_RESULT_PASS_SAVE_FAILED:
        message("Loi luu pass", "Hay khoi dong lai", 2000U);
        break;
    default:
        message("Khong thuc hien", NULL, 1500U);
        break;
    }
}
