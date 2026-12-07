#include "esp_trace.h"
#include "network_trace.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void expect_bytes(uint8_t direction, const uint8_t *expected, unsigned length)
{
    EspTraceChunk_t chunk;
    unsigned position = 0;
    while (EspTrace_Pop(&chunk))
    {
        assert(chunk.direction == direction);
        assert(chunk.length > 0 && chunk.length <= ESP_TRACE_CHUNK_SIZE);
        assert(position + chunk.length <= length);
        assert(!memcmp(chunk.data,expected + position,chunk.length));
        position += chunk.length;
    }
    assert(position == length);
}

int main(void)
{
    uint8_t packet[640];
    for (unsigned i=0;i<sizeof(packet);i++) packet[i]=(uint8_t)i;
    EspTrace_Init();
    assert(EspTrace_CanWriteTx(sizeof(packet)));
    assert(EspTrace_WriteTx(packet,sizeof(packet)));
    assert(!EspTrace_CanWriteTx(1));
    expect_bytes(ESP_TRACE_TX,packet,sizeof(packet));
    assert(EspTrace_CanWriteTx(sizeof(packet)));
    puts("PASS trace: full 640-byte TX retained byte-for-byte and capacity backpressure works");

    EspTrace_Init();
    for (unsigned i=0;i<sizeof(packet);i++) EspTrace_WriteRx(packet[i]);
    EspTrace_WriteRx(0xFF);
    uint32_t tx,rx;
    assert(EspTrace_TakeLost(&tx,&rx));
    assert(tx==0 && rx==1);
    assert(!EspTrace_TakeLost(&tx,&rx));
    expect_bytes(ESP_TRACE_RX,packet,sizeof(packet));
    puts("PASS trace: full RX retained and overflow is explicitly counted");

    EspTrace_Init();
    const uint8_t command[]="AT\r\n", reply[]="\r\nOK\r\n";
    assert(EspTrace_WriteTx(command,sizeof(command)-1));
    for (unsigned i=0;i<sizeof(reply)-1;i++) EspTrace_WriteRx(reply[i]);
    EspTraceChunk_t chunk;
    assert(EspTrace_Pop(&chunk) && chunk.direction==ESP_TRACE_TX && chunk.length==sizeof(command)-1);
    assert(!memcmp(chunk.data,command,chunk.length));
    assert(EspTrace_Pop(&chunk) && chunk.direction==ESP_TRACE_RX && chunk.length==sizeof(reply)-1);
    assert(!memcmp(chunk.data,reply,chunk.length));
    assert(!EspTrace_Pop(&chunk));
    for(unsigned repeat=0;repeat<100;repeat++)
    {
        assert(EspTrace_WriteTx(command,sizeof(command)-1));
        expect_bytes(ESP_TRACE_TX,command,sizeof(command)-1);
    }
    puts("PASS trace: TX/RX directions and ring wrap-around");

    char line[144];
    const uint8_t raw[]={'A','\r','\n','\t','\\',0,0x1B,0xFF};
    size_t n=NetworkTrace_Format(ESP_TRACE_RX,raw,sizeof(raw),line,sizeof(line));
    assert(n==strlen(line));
    assert(!strcmp(line,"[ESP RX] A\\r\\n\\t\\\\\\x00\\x1B\\xFF\r\n"));
    assert(!NetworkTrace_Format(ESP_TRACE_RX,raw,sizeof(raw),line,10));
    uint8_t nonprintable[32]; memset(nonprintable,0,sizeof(nonprintable));
    assert(NetworkTrace_Format(ESP_TRACE_TX,nonprintable,sizeof(nonprintable),line,sizeof(line))==139);
    puts("PASS trace formatter: CR/LF, binary bytes, backslashes and worst-case full chunk");
    return 0;
}
