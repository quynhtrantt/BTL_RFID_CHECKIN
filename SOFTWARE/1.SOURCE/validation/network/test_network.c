#include "app_network.h"
#include "network_protocol.h"
#include "bsp_esp.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t now;
static char incoming[4096], output[8192];
static unsigned in_head, in_tail, uploads, resets;
static unsigned response_code, expected_length;
static bool omit_at, omit_http, lose_rx;
static unsigned wifi_failure, wifi_queries, ssl_attempts;
static unsigned scan_uploads;
static uint32_t rx_count;
static char last_scan_body[448], last_scan_key[80];
static FILE *fixtures;

static void feed(NetworkProtocol_t *p, const char *text)
{
    while (*text) NetworkProtocol_Feed(p, (uint8_t)*text++);
}

static void ipd(NetworkProtocol_t *p, const char *payload)
{
    char header[32];
    snprintf(header, sizeof(header), "+IPD,%u:", (unsigned)strlen(payload));
    feed(p, header);
    feed(p, payload);
}

static void parser_tests(void)
{
    NetworkProtocol_t p;
    NetworkProtocol_Reset(&p);
    feed(&p, "O"); assert(p.flags == 0U);
    feed(&p, "K\r\n> ");
    assert((p.flags & (NETWORK_REPLY_OK | NETWORK_REPLY_PROMPT)) == (NETWORK_REPLY_OK | NETWORK_REPLY_PROMPT));
    NetworkProtocol_Reset(&p);
    ipd(&p, "HTTP/1.");
    ipd(&p, "1 200 OK\r\nContent-Length: 0\r\n\r\n");
    assert(p.http_status == 200U);
    NetworkProtocol_Reset(&p);
    ipd(&p, "HTTP/1.1 401 Unauthorized\r\n\r\nERROR\r\nSEND OK\r\n>\r\nHTTP/1.1 200 OK\r\n");
    assert(p.http_status == 401U);
    assert(p.flags == 0U); /* HTTP payload must never become AT tokens. */
    NetworkProtocol_Reset(&p);
    feed(&p, "HTTP/1.1 200 OK\r\n");
    assert(p.http_status == 0U); /* Only trust status inside +IPD frames. */
    NetworkProtocol_Reset(&p);
    for (unsigned i = 0; i < 300; i++) NetworkProtocol_Feed(&p, 'A');
    feed(&p, "\r\nSEND FAIL\r\n");
    assert(p.flags & NETWORK_REPLY_ERROR);
    NetworkProtocol_Reset(&p);
    feed(&p, "+IPD,999999999:");
    assert(p.flags & NETWORK_REPLY_ERROR);
    puts("PASS parser: fragmented IPD, HTTP/AT isolation, overflow and failure tokens");
    NetworkProtocol_Reset(&p);
    feed(&p, "+CWJAP:\"MyWifi\",\"aa:bb:cc:dd:ee:ff\",6,-50\r\n+CIFSR:STAIP,\"192.168.1.10\"\r\nSTATUS:2\r\nOK\r\n");
    assert(p.wifi_ap && p.wifi_ip && p.wifi_status == 2U);
    const char *bad_ips[] = { "0.0.0.0", "192.168.1.999", "1.2.3", "1.2.3.4extra" };
    for (unsigned i = 0; i < sizeof(bad_ips)/sizeof(bad_ips[0]); i++)
    {
        char line[80]; NetworkProtocol_Reset(&p);
        snprintf(line,sizeof(line),"+CIFSR:STAIP,\"%s\"\r\n",bad_ips[i]);
        feed(&p,line); assert(!p.wifi_ip);
    }
    NetworkProtocol_Reset(&p);
    ipd(&p,"+CWJAP:\"Fake\"\r\n+CIFSR:STAIP,\"1.2.3.4\"\r\nSTATUS:2\r\n");
    assert(!p.wifi_ap && !p.wifi_ip && p.wifi_status == 0U);
    puts("PASS Wi-Fi parser: AP, station IPv4, status and payload isolation");
}

static void enqueue(const char *text)
{
    while (*text)
    {
        assert(in_head < sizeof(incoming));
        incoming[in_head++] = *text++;
    }
}

bool BSP_ESP_Init(void) { return true; }
void BSP_ESP_Task(void) {}
bool BSP_ESP_Busy(void) { return false; }
uint32_t BSP_ESP_Millis(void) { return now; }
bool BSP_ESP_LockOutput(void) { return true; }
uint32_t BSP_ESP_BootNonce(void) { return 0x1234ABCDU; }
uint32_t BSP_ESP_RxCount(void) { return rx_count; }
uint32_t BSP_ESP_ErrorBits(void) { return 0U; }
void BSP_ESP_ClearDiagnostics(void) { rx_count = 0U; }
void vTaskDelay(uint32_t ticks) { now += ticks; }
void BSP_ESP_ResetIO(void) { in_head = in_tail = 0; resets++; }
int BSP_ESP_ReadByte(uint8_t *value)
{
    if (lose_rx) { lose_rx = false; return -1; }
    if (in_head == in_tail) { in_head = in_tail = 0; return 0; }
    *value = (uint8_t)incoming[in_tail++];
    rx_count++;
    return 1;
}

bool BSP_ESP_Send(const uint8_t *data, uint16_t length)
{
    char text[641];
    assert(length < sizeof(text));
    memcpy(text, data, length); text[length] = 0;
    if (!strncmp(text,"PUT ",4) || !strncmp(text,"PATCH ",6))
    {
        assert(expected_length == length);
        bool scan = !strncmp(text,"PATCH ",6);
        assert(strstr(text,scan ? "PATCH /accessControl.json HTTP/1.1\r\n" : "PUT /accessControl/devices/door-01.json HTTP/1.1\r\n"));
        assert(!strstr(text,"?auth="));
        unsigned body_length = 0;
        assert(sscanf(strstr(text,"Content-Length:"),"Content-Length: %u",&body_length) == 1);
        const char *body = strstr(text,"\r\n\r\n") + 4;
        assert(strlen(body) == body_length);
        assert(strstr(body,"\"lastSeen\":{\".sv\":\"timestamp\"}"));
        assert(strstr(body,"\"lockOutput\":\"on\""));
        if (fixtures != NULL) fprintf(fixtures,"%s\n",body);
        if (scan)
        {
            assert(strstr(body,"\"events/door-01/"));
            assert(strstr(body,"\"devices/door-01\""));
            assert(strstr(body,"\"direction\":\"unknown\""));
            assert(strlen(body) < sizeof(last_scan_body));
            strcpy(last_scan_body,body);
            const char *end = strchr(body + 2,'"');
            assert(end != NULL && (size_t)(end - body - 2) < sizeof(last_scan_key));
            memcpy(last_scan_key, body + 2, (size_t)(end - body - 2));
            last_scan_key[end - body - 2] = 0;
            scan_uploads++;
        }
        uploads++;
        enqueue("SEND OK\r\n");
        if (!omit_http)
        {
            char payload[160], header[32];
            snprintf(payload,sizeof(payload),"HTTP/1.1 %u Result\r\nContent-Length: 0\r\n\r\n",response_code);
            snprintf(header,sizeof(header),"+IPD,%u:",(unsigned)strlen(payload));
            enqueue(header); enqueue(payload); enqueue("\r\nCLOSED\r\n");
        }
    }
    else if (!strncmp(text,"AT+CIPSEND=",11))
    {
        assert(sscanf(text,"AT+CIPSEND=%u",&expected_length)==1);
        enqueue("OK\r\n> ");
    }
    else if (!strcmp(text,"AT+CWJAP?\r\n"))
    {
        wifi_queries++;
        enqueue(wifi_failure == 1U ? "No AP\r\nOK\r\n" : "+CWJAP:\"MyWifi\",\"aa:bb:cc:dd:ee:ff\",6,-50\r\nOK\r\n");
    }
    else if (!strcmp(text,"AT+CIFSR\r\n"))
        enqueue(wifi_failure == 2U ? "+CIFSR:STAIP,\"0.0.0.0\"\r\nOK\r\n" : "+CIFSR:STAIP,\"192.168.1.10\"\r\nOK\r\n");
    else if (!strcmp(text,"AT+CIPSTATUS\r\n"))
        enqueue(wifi_failure == 3U ? "STATUS:5\r\nOK\r\n" : "STATUS:2\r\nOK\r\n");
    else if (!strncmp(text,"AT+CIPSTART=",12)) { ssl_attempts++; enqueue("CONNECT\r\nOK\r\n"); }
    else if (!strncmp(text,"AT+CIPCLOSE",11)) enqueue("ERROR\r\n");
    else if (!(omit_at && !strcmp(text,"AT\r\n"))) enqueue("OK\r\n");
    return true;
}

static void collect_logs(void)
{
    char text[64];
    while (App_Network_PopLog(text,sizeof(text)))
    {
        assert(strlen(output) + strlen(text) + 2 < sizeof(output));
        strcat(output,text); strcat(output,"\n");
    }
}

static void run_for(unsigned milliseconds)
{
    for (unsigned i = 0; i < milliseconds; i += 5)
    {
        now += 5;
        App_Network_Task();
        collect_logs();
    }
}

static void reset_test(void)
{
    now = 0; in_head = in_tail = uploads = resets = expected_length = scan_uploads = 0;
    last_scan_body[0] = last_scan_key[0] = 0;
    omit_at = omit_http = lose_rx = false;
    wifi_failure = wifi_queries = ssl_attempts = 0U;
    response_code = 200; output[0] = 0;
    assert(App_Network_Init());
}

int main(void)
{
    const char *fixture_path = getenv("NETWORK_TEST_FIXTURES");
    if (fixture_path != NULL) fixtures = fopen(fixture_path,"w");
    parser_tests();
    reset_test(); run_for(3500);
    assert(uploads == 1U);
    assert(strstr(output,"AT OK; UART connected"));
    assert(strstr(output,"[WIFI] AP connected"));
    assert(strstr(output,"[WIFI] IP OK"));
    assert(strstr(output,"[WIFI] READY status=2"));
    assert(strstr(output,"[ESP] SEND OK"));
    assert(strstr(output,"[FIREBASE] HTTP 200 OK"));
    run_for(16000);
    assert(uploads == 2U);
    puts("PASS heartbeat: correct PUT, byte lengths, server timestamps, SEND OK and 15-second repeat");
    reset_test(); response_code = 401; run_for(3500);
    assert(strstr(output,"HTTP 401 ERR"));
    assert(!strstr(output,"HTTP 200"));
    assert(resets > 0U);
    puts("PASS HTTP rejection does not report success");
    reset_test(); omit_http = true; run_for(19000);
    assert(strstr(output,"SEND OK"));
    assert(strstr(output,"TIMEOUT"));
    assert(!strstr(output,"HTTP 200"));
    puts("PASS SEND OK without HTTP response times out");
    reset_test(); omit_at = true; run_for(6000);
    assert(strstr(output,"TIMEOUT")); assert(uploads == 0U);
    assert(strstr(output,"stage=2 cmd=0 rx=0 uart=0x0000"));
    assert(wifi_queries == 0U && ssl_attempts == 0U);
    omit_at = false; run_for(6000);
    assert(strstr(output,"HTTP 200"));
    puts("PASS AT timeout followed by recovery");
    for (unsigned failure = 1U; failure <= 3U; failure++)
    {
        reset_test(); wifi_failure = failure; run_for(3500);
        assert(strstr(output,"[WIFI] NOT READY"));
        assert(ssl_attempts == 0U && uploads == 0U);
        wifi_failure = 0U; run_for(6000);
        assert(uploads == 1U && strstr(output,"[WIFI] READY"));
    }
    puts("PASS no AP, zero IP and disconnected status block SSL; recovery retries Wi-Fi checks");
    reset_test(); lose_rx = true; run_for(20);
    assert(strstr(output,"RX ERR"));
    assert(!strstr(output,"HTTP 200"));
    puts("PASS RX overflow/error recovery");
    const uint8_t uid[] = {0xA1,0x25,0xE5,0x00};
    const uint32_t rtc = 1796433300U - 946684800U + 25200U;
    reset_test();
    assert(App_Network_QueueScan(uid,4,"Test \"name\"",NETWORK_SCAN_ACCEPTED,rtc,true));
    run_for(3500);
    assert(scan_uploads == 1U);
    assert(strstr(last_scan_body,"\"uid\":\"A125E500\""));
    assert(strstr(last_scan_body,"\"timestamp\":1796433300000"));
    assert(strstr(last_scan_body,"\"type\":\"access_granted\""));
    assert(strstr(last_scan_body,"Test \\\"name\\\""));
    assert(strstr(output,"UID HTTP 200 OK"));
    puts("PASS scan: accepted UID, escaped name, RTC UTC+7 conversion and heartbeat in one PATCH");
    char previous_key[80]; strcpy(previous_key,last_scan_key);
    assert(App_Network_QueueScan(uid,4,NULL,NETWORK_SCAN_UNKNOWN,rtc,true));
    run_for(1000);
    assert(scan_uploads == 2U);
    assert(strcmp(previous_key,last_scan_key));
    assert(strstr(last_scan_body,"\"type\":\"access_denied\""));
    assert(strstr(last_scan_body,"The chua dang ky"));
    puts("PASS repeated same UID creates distinct events; rejected cards are logged");
    reset_test();
    assert(App_Network_QueueScan(uid,4,NULL,NETWORK_SCAN_RTC_ERROR,0,false));
    run_for(3500);
    assert(strstr(last_scan_body,"\"timestamp\":{\".sv\":\"timestamp\"}"));
    assert(strstr(last_scan_body,"\"timeSource\":\"server\""));
    puts("PASS RTC unavailable uses explicit server-time fallback");
    reset_test(); omit_http = true;
    assert(App_Network_QueueScan(uid,4,NULL,NETWORK_SCAN_UNKNOWN,rtc,true));
    run_for(19000);
    strcpy(previous_key,last_scan_key);
    omit_http = false; run_for(6000);
    assert(scan_uploads == 2U);
    assert(!strcmp(previous_key,last_scan_key));
    assert(strstr(output,"UID HTTP 200 OK"));
    puts("PASS failed event keeps the same key until confirmed HTTP success");
    reset_test();
    for (unsigned i=0;i<4;i++) assert(App_Network_QueueScan(uid,4,NULL,NETWORK_SCAN_UNKNOWN,rtc,true));
    assert(!App_Network_QueueScan(uid,4,NULL,NETWORK_SCAN_UNKNOWN,rtc,true));
    collect_logs(); assert(strstr(output,"QUEUE FULL"));
    run_for(5000); assert(scan_uploads == 4U);
    puts("PASS bounded queue preserves pending events and reports overflow");
    reset_test();
    char control_name[17]; memset(control_name,1,16); control_name[16]=0;
    assert(App_Network_QueueScan(uid,4,control_name,NETWORK_SCAN_ACCEPTED,rtc,true));
    run_for(3500); assert(scan_uploads == 1U);
    assert(!App_Network_QueueScan(uid,4,NULL,(NetworkScanResult_t)-1,rtc,true));
    puts("PASS maximum escaped name fits request and invalid result is rejected");
    if (fixtures != NULL) fclose(fixtures);
    return 0;
}
