#ifndef NETWORK_CONFIG_H
#define NETWORK_CONFIG_H

/* ESP uses its existing saved Wi-Fi connection. USART2: 115200, 8N1. */
#define NETWORK_FIREBASE_HOST "test-a2bf5-default-rtdb.asia-southeast1.firebasedatabase.app"
#define NETWORK_HEARTBEAT_PATH "/accessControl/devices/door-01.json"
#define NETWORK_UPDATE_PATH "/accessControl.json"
/* RTC currently stores local Vietnam time. Set 0 only if RTC is changed to UTC. */
#define NETWORK_RTC_UTC_OFFSET_SECONDS (7U * 3600U)
#define NETWORK_SCAN_QUEUE_CAPACITY 4U
#define NETWORK_HEARTBEAT_MS 15000U
#define NETWORK_RETRY_MS 5000U
#define NETWORK_CONNECT_TIMEOUT_MS 30000U
#define NETWORK_HTTP_TIMEOUT_MS 15000U

#endif
