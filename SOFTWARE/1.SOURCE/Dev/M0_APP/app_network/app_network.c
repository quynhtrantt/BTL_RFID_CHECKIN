#include "app_network.h"
#include "network_config.h"
#include "network_protocol.h"
#include "bsp_esp.h"
#include "printf.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>

typedef enum
{
    NET_BOOT,
    NET_SEND_SETUP,
    NET_WAIT_SETUP,
    NET_SEND_CLOSE,
    NET_WAIT_CLOSE,
    NET_SEND_CONNECT,
    NET_WAIT_CONNECT,
    NET_SEND_LENGTH,
    NET_WAIT_PROMPT,
    NET_SEND_PAYLOAD,
    NET_WAIT_HTTP,
    NET_INTERVAL,
    NET_RETRY
} NetworkState_t;

typedef enum { LOG_READY, LOG_SEND_OK, LOG_HTTP, LOG_ERROR, LOG_TIMEOUT, LOG_RX_LOST,
               LOG_SCAN_QUEUED, LOG_QUEUE_FULL, LOG_SCAN_HTTP,
               LOG_AT_OK, LOG_WIFI_AP, LOG_WIFI_IP, LOG_WIFI_READY, LOG_WIFI_FAIL } LogType_t;
typedef struct { uint8_t type, stage; uint16_t code, rx_count, uart_error; } NetworkLog_t;

typedef struct
{
    uint32_t utc_seconds, sequence;
    uint8_t uid[10];
    char name[17];
    uint8_t size, result;
} ScanEvent_t;

enum { SETUP_AT, SETUP_ECHO, SETUP_WIFI_AP, SETUP_WIFI_IP, SETUP_WIFI_STATUS };
static const char *const setup_commands[] = {
    "AT\r\n", "ATE0\r\n", "AT+CWJAP?\r\n", "AT+CIFSR\r\n", "AT+CIPSTATUS\r\n",
    "AT+CIPMODE=0\r\n", "AT+CIPMUX=0\r\n",
    "AT+CIPRECVMODE=0\r\n", "AT+CIPDINFO=0\r\n",
    "AT+CIPSSLCSNI=\"" NETWORK_FIREBASE_HOST "\"\r\n"
};
static const char connect_command[] = "AT+CIPSTART=\"SSL\",\"" NETWORK_FIREBASE_HOST "\",443\r\n";
static NetworkProtocol_t parser;
static NetworkState_t state;
static uint32_t state_started, last_success;
static uint8_t setup_index;
static bool initialized, closing_success, send_reported, upload_selected, upload_scan;
static char request[640], length_command[40];
static uint16_t request_length;
static NetworkLog_t logs[8];
static uint8_t log_head, log_tail, log_count;
static ScanEvent_t scans[NETWORK_SCAN_QUEUE_CAPACITY];
static uint8_t scan_head, scan_tail, scan_count;
static uint32_t boot_nonce, scan_sequence;

static void report(LogType_t type, uint16_t code)
{
    taskENTER_CRITICAL();
    if (log_count < sizeof(logs) / sizeof(logs[0]))
    {
        uint32_t rx = BSP_ESP_RxCount();
        logs[log_head] = (NetworkLog_t){ (uint8_t)type, (uint8_t)state, code,
            (uint16_t)(rx > 65535U ? 65535U : rx), (uint16_t)BSP_ESP_ErrorBits() };
        log_head = (uint8_t)((log_head + 1U) % (sizeof(logs) / sizeof(logs[0])));
        log_count++;
    }
    taskEXIT_CRITICAL();
}

bool App_Network_PopLog(char *text, size_t capacity)
{
    if (text == NULL || capacity < 64U) return false;
    taskENTER_CRITICAL();
    if (log_count == 0U)
    {
        taskEXIT_CRITICAL();
        return false;
    }
    NetworkLog_t log = logs[log_tail];
    log_tail = (uint8_t)((log_tail + 1U) % (sizeof(logs) / sizeof(logs[0])));
    log_count--;
    taskEXIT_CRITICAL();
    switch (log.type)
    {
    case LOG_READY: snprintf(text, capacity, "[ESP] USART2 READY 115200 8N1"); break;
    case LOG_SEND_OK: snprintf(text, capacity, "[ESP] SEND OK"); break;
    case LOG_AT_OK: snprintf(text, capacity, "[ESP] AT OK; UART connected"); break;
    case LOG_WIFI_AP: snprintf(text, capacity, "[WIFI] AP connected; see ESP RX for SSID/RSSI"); break;
    case LOG_WIFI_IP: snprintf(text, capacity, "[WIFI] IP OK; see ESP RX for station IP"); break;
    case LOG_WIFI_READY: snprintf(text, capacity, "[WIFI] READY status=%u; starting Firebase", (unsigned)log.code); break;
    case LOG_WIFI_FAIL: snprintf(text, capacity, "[WIFI] NOT READY cmd=%u; retry in 5s", (unsigned)log.code); break;
    case LOG_HTTP: snprintf(text, capacity, "[FIREBASE] HTTP %u %s", (unsigned)log.code, log.code == 200U ? "OK" : "ERR"); break;
    case LOG_TIMEOUT:
    case LOG_RX_LOST:
    case LOG_ERROR:
        snprintf(text, capacity, "[ESP] %s stage=%u cmd=%u rx=%u uart=0x%04X",
            log.type == LOG_TIMEOUT ? "TIMEOUT" : log.type == LOG_RX_LOST ? "RX ERR" : "ERR",
            (unsigned)log.stage, (unsigned)log.code, (unsigned)log.rx_count, (unsigned)log.uart_error);
        break;
    case LOG_SCAN_QUEUED: snprintf(text, capacity, "[RFID] UID QUEUED seq=%u", (unsigned)log.code); break;
    case LOG_QUEUE_FULL: snprintf(text, capacity, "[RFID] QUEUE FULL; scan not uploaded"); break;
    case LOG_SCAN_HTTP: snprintf(text, capacity, "[FIREBASE] UID HTTP %u %s", (unsigned)log.code, log.code == 200U ? "OK" : "ERR"); break;
    default: snprintf(text, capacity, "[ESP] ERR"); break;
    }
    return true;
}

bool App_Network_QueueScan(const uint8_t *uid, uint8_t size, const char *name,
                          NetworkScanResult_t result, uint32_t rtc_seconds, bool rtc_valid)
{
    if (!initialized || uid == NULL || size < 4U || size > 10U ||
        (unsigned)result > NETWORK_SCAN_RTC_ERROR || (result == NETWORK_SCAN_ACCEPTED && size != 4U)) return false;
    taskENTER_CRITICAL();
    if (scan_count >= NETWORK_SCAN_QUEUE_CAPACITY)
    {
        taskEXIT_CRITICAL();
        report(LOG_QUEUE_FULL, 0U);
        return false;
    }
    ScanEvent_t *event = &scans[scan_head];
    memset(event, 0, sizeof(*event));
    memcpy(event->uid, uid, size);
    event->size = size;
    event->result = (uint8_t)result;
    event->sequence = ++scan_sequence;
    uint64_t utc = (uint64_t)rtc_seconds + 946684800U;
    if (rtc_valid && utc >= NETWORK_RTC_UTC_OFFSET_SECONDS)
    {
        utc -= NETWORK_RTC_UTC_OFFSET_SECONDS;
        if (utc >= 946684800U && utc <= 4102444799ULL) event->utc_seconds = (uint32_t)utc;
    }
    if (name != NULL && result == NETWORK_SCAN_ACCEPTED)
    {
        unsigned n = 0;
        while (n < sizeof(event->name) - 1U && name[n]) n++;
        /* Do not truncate a UTF-8 code point at the byte limit. */
        while (n > 0U && (((uint8_t)name[n] & 0xC0U) == 0x80U)) n--;
        memcpy(event->name, name, n);
    }
    uint16_t sequence = (uint16_t)event->sequence;
    scan_head = (uint8_t)((scan_head + 1U) % NETWORK_SCAN_QUEUE_CAPACITY);
    scan_count++;
    taskEXIT_CRITICAL();
    report(LOG_SCAN_QUEUED, sequence);
    return true;
}

static bool pending_scans(void)
{
    taskENTER_CRITICAL();
    bool pending = scan_count != 0U;
    taskEXIT_CRITICAL();
    return pending;
}

static void enter(NetworkState_t next)
{
    state = next;
    state_started = BSP_ESP_Millis();
}

static bool elapsed(uint32_t duration)
{
    return (uint32_t)(BSP_ESP_Millis() - state_started) >= duration;
}

static void retry(LogType_t reason)
{
    report(reason, state == NET_WAIT_SETUP ? setup_index : 0U);
    BSP_ESP_ResetIO();
    NetworkProtocol_Reset(&parser);
    setup_index = 0U;
    enter(NET_RETRY);
}

static bool transmit(const char *data, uint16_t length)
{
    if (BSP_ESP_Send((const uint8_t *)data, length)) return true;
    if (!BSP_ESP_Busy()) retry(LOG_ERROR);
    else if (elapsed(1000U)) retry(LOG_TIMEOUT);
    return false;
}

static bool command(const char *text, NetworkState_t next)
{
    if (!BSP_ESP_Busy()) BSP_ESP_ClearDiagnostics();
    if (!transmit(text, (uint16_t)strlen(text))) return false;
    NetworkProtocol_Reset(&parser);
    enter(next);
    return true;
}

static void escape_name(const char *name, char output[97])
{
    static const char hex[] = "0123456789ABCDEF";
    unsigned out = 0;
    for (unsigned i = 0; i < 16U && name[i]; i++)
    {
        uint8_t c = (uint8_t)name[i];
        if (c == '"' || c == '\\') { output[out++] = '\\'; output[out++] = (char)c; }
        else if (c < 0x20U)
        {
            memcpy(output + out, "\\u00", 4U); out += 4U;
            output[out++] = hex[c >> 4]; output[out++] = hex[c & 15U];
        }
        else output[out++] = (char)c;
    }
    output[out] = 0;
}

static int build_scan_body(char *body, size_t capacity)
{
    const ScanEvent_t *event = &scans[scan_tail]; /* Tail remains reserved until HTTP 200. */
    static const char hex[] = "0123456789ABCDEF";
    static const char *const reasons[] = { "", "The chua dang ky", "UID chua ho tro", "Loi gio RTC" };
    char uid[21], name[97], timestamp[32];
    for (unsigned i = 0; i < event->size; i++)
    {
        uid[i * 2U] = hex[event->uid[i] >> 4];
        uid[i * 2U + 1U] = hex[event->uid[i] & 15U];
    }
    uid[event->size * 2U] = 0;
    escape_name(event->name, name);
    if (event->utc_seconds != 0U) snprintf(timestamp, sizeof(timestamp), "%lu000", (unsigned long)event->utc_seconds);
    else memcpy(timestamp, "{\".sv\":\"timestamp\"}", sizeof("{\".sv\":\"timestamp\"}"));
    return snprintf(body, capacity,
        "{\"events/door-01/%08lX-%08lX-%08lX\":{"
        "\"timestamp\":%s,\"type\":\"%s\",\"uid\":\"%s\",\"name\":\"%s\","
        "\"direction\":\"unknown\",\"reason\":\"%s\",\"timeSource\":\"%s\"},"
        "\"devices/door-01\":{\"name\":\"Cua chinh\",\"lastSeen\":{\".sv\":\"timestamp\"},"
        "\"lockOutput\":\"%s\",\"lockUpdatedAt\":{\".sv\":\"timestamp\"}}}",
        (unsigned long)boot_nonce, (unsigned long)event->utc_seconds, (unsigned long)event->sequence,
        timestamp, event->result == NETWORK_SCAN_ACCEPTED ? "access_granted" : "access_denied", uid, name,
        reasons[event->result], event->utc_seconds != 0U ? "rtc" : "server", BSP_ESP_LockOutput() ? "on" : "off");
}

static bool build_request(void)
{
    char body[448];
    int body_length;
    if (upload_scan) body_length = build_scan_body(body, sizeof(body));
    else body_length = snprintf(body, sizeof(body),
        "{\"name\":\"Cua chinh\",\"lastSeen\":{\".sv\":\"timestamp\"},"
        "\"lockOutput\":\"%s\",\"lockUpdatedAt\":{\".sv\":\"timestamp\"}}",
        BSP_ESP_LockOutput() ? "on" : "off");
    if (body_length < 0 || (unsigned)body_length >= sizeof(body)) return false;
    int size = snprintf(request, sizeof(request),
        "%s %s HTTP/1.1\r\n"
        "Host: " NETWORK_FIREBASE_HOST "\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: %u\r\nConnection: close\r\n\r\n%s",
        upload_scan ? "PATCH" : "PUT", upload_scan ? NETWORK_UPDATE_PATH : NETWORK_HEARTBEAT_PATH,
        (unsigned)body_length, body);
    if (size < 0 || (unsigned)size >= sizeof(request)) return false;
    request_length = (uint16_t)size;
    snprintf(length_command, sizeof(length_command), "AT+CIPSEND=%u\r\n", (unsigned)request_length);
    return true;
}

bool App_Network_Init(void)
{
    initialized = BSP_ESP_Init();
    NetworkProtocol_Reset(&parser);
    log_head = log_tail = log_count = 0U;
    setup_index = 0U;
    closing_success = false;
    upload_selected = upload_scan = false;
    scan_head = scan_tail = scan_count = 0U;
    scan_sequence = 0U;
    boot_nonce = BSP_ESP_BootNonce();
    enter(NET_BOOT);
    report(initialized ? LOG_READY : LOG_ERROR, 0U);
    return initialized;
}

void App_Network_Task(void)
{
    if (!initialized) return;
    BSP_ESP_Task();
    for (unsigned i = 0; i < 256U; i++)
    {
        uint8_t byte;
        int result = BSP_ESP_ReadByte(&byte);
        if (result == 0) break;
        if (result < 0) { retry(LOG_RX_LOST); return; }
        NetworkProtocol_Feed(&parser, byte);
    }
    if ((parser.flags & (NETWORK_REPLY_RESET | NETWORK_REPLY_OFFLINE)) &&
        state != NET_BOOT && state != NET_RETRY)
    {
        retry(LOG_ERROR);
        return;
    }
    switch (state)
    {
    case NET_BOOT:
        if (elapsed(2000U)) enter(NET_SEND_SETUP);
        break;
    case NET_SEND_SETUP:
        command(setup_commands[setup_index], NET_WAIT_SETUP);
        break;
    case NET_WAIT_SETUP:
        if (parser.flags & NETWORK_REPLY_ERROR)
        {
            if (setup_index >= SETUP_WIFI_AP && setup_index <= SETUP_WIFI_STATUS) report(LOG_WIFI_FAIL, setup_index);
            retry(LOG_ERROR);
        }
        else if (parser.flags & NETWORK_REPLY_OK)
        {
            bool wifi_valid = (setup_index != SETUP_WIFI_AP || parser.wifi_ap) &&
                              (setup_index != SETUP_WIFI_IP || parser.wifi_ip) &&
                              (setup_index != SETUP_WIFI_STATUS ||
                               (parser.wifi_status >= 2U && parser.wifi_status <= 4U));
            if (!wifi_valid)
            {
                report(LOG_WIFI_FAIL, setup_index);
                retry(LOG_ERROR);
                break;
            }
            if (setup_index == SETUP_AT) report(LOG_AT_OK, 0U);
            else if (setup_index == SETUP_WIFI_AP) report(LOG_WIFI_AP, 0U);
            else if (setup_index == SETUP_WIFI_IP) report(LOG_WIFI_IP, 0U);
            else if (setup_index == SETUP_WIFI_STATUS) report(LOG_WIFI_READY, parser.wifi_status);
            if (++setup_index < sizeof(setup_commands) / sizeof(setup_commands[0])) enter(NET_SEND_SETUP);
            else { closing_success = false; enter(NET_SEND_CLOSE); }
        }
        else if (elapsed(3000U)) retry(LOG_TIMEOUT);
        break;
    case NET_SEND_CLOSE:
        command("AT+CIPCLOSE\r\n", NET_WAIT_CLOSE);
        break;
    case NET_WAIT_CLOSE:
        /* ERROR is expected when the HTTP server already closed the socket. */
        if ((parser.flags & (NETWORK_REPLY_OK | NETWORK_REPLY_ERROR)) || elapsed(2000U))
        {
            enter(closing_success ? NET_INTERVAL : NET_SEND_CONNECT);
        }
        break;
    case NET_SEND_CONNECT:
        if (!upload_selected)
        {
            upload_scan = pending_scans();
            upload_selected = true;
        }
        command(connect_command, NET_WAIT_CONNECT);
        break;
    case NET_WAIT_CONNECT:
        if (parser.flags & NETWORK_REPLY_ERROR) retry(LOG_ERROR);
        else if (parser.flags & NETWORK_REPLY_OK)
        {
            if (build_request()) enter(NET_SEND_LENGTH);
            else retry(LOG_ERROR);
        }
        else if (elapsed(NETWORK_CONNECT_TIMEOUT_MS)) retry(LOG_TIMEOUT);
        break;
    case NET_SEND_LENGTH:
        command(length_command, NET_WAIT_PROMPT);
        break;
    case NET_WAIT_PROMPT:
        if (parser.flags & (NETWORK_REPLY_ERROR | NETWORK_REPLY_CLOSED)) retry(LOG_ERROR);
        else if (parser.flags & NETWORK_REPLY_PROMPT) enter(NET_SEND_PAYLOAD);
        else if (elapsed(5000U)) retry(LOG_TIMEOUT);
        break;
    case NET_SEND_PAYLOAD:
        if (transmit(request, request_length))
        {
            NetworkProtocol_Reset(&parser);
            send_reported = false;
            enter(NET_WAIT_HTTP);
        }
        break;
    case NET_WAIT_HTTP:
        if (!send_reported && (parser.flags & NETWORK_REPLY_SEND_OK))
        {
            report(LOG_SEND_OK, 0U);
            send_reported = true;
        }
        if (parser.http_status >= 200U)
        {
            report(upload_scan ? LOG_SCAN_HTTP : LOG_HTTP, parser.http_status);
            if (parser.http_status == 200U)
            {
                last_success = BSP_ESP_Millis();
                if (upload_scan)
                {
                    taskENTER_CRITICAL();
                    scan_tail = (uint8_t)((scan_tail + 1U) % NETWORK_SCAN_QUEUE_CAPACITY);
                    scan_count--;
                    taskEXIT_CRITICAL();
                }
                upload_selected = upload_scan = false;
                closing_success = true;
                enter(NET_SEND_CLOSE);
            }
            else retry(LOG_ERROR);
        }
        else if (parser.flags & (NETWORK_REPLY_ERROR | NETWORK_REPLY_CLOSED)) retry(LOG_ERROR);
        else if (elapsed(NETWORK_HTTP_TIMEOUT_MS)) retry(LOG_TIMEOUT);
        break;
    case NET_INTERVAL:
        if (pending_scans() || (uint32_t)(BSP_ESP_Millis() - last_success) >= NETWORK_HEARTBEAT_MS)
        {
            closing_success = false;
            enter(NET_SEND_CONNECT);
        }
        break;
    case NET_RETRY:
        if (elapsed(NETWORK_RETRY_MS))
        {
            BSP_ESP_ResetIO();
            NetworkProtocol_Reset(&parser);
            enter(NET_SEND_SETUP);
        }
        break;
    default:
        retry(LOG_ERROR);
        break;
    }
}

void App_Network_FreeRtos(void *argument)
{
    (void)argument;
    for (;;)
    {
        App_Network_Task();
        vTaskDelay(pdMS_TO_TICKS(5U));
    }
}
