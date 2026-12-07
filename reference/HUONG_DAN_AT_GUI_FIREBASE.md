# Hướng dẫn ESP8266 AT gửi heartbeat và UID lên website

## 1. Luồng hoạt động và kết quả đã kiểm chứng

```text
STM32 → UART2 → ESP8266 AT → HTTPS → Firebase Realtime Database → Website
```

Website không nhận lệnh AT. ESP nhận AT từ STM32 hoặc USB–UART để mở kết nối và gửi HTTP tới Firebase; website theo dõi các nhánh dữ liệu Firebase.

Thông số của dự án:

| Hạng mục | Giá trị |
| --- | --- |
| Firmware ESP | ESP-WROOM-02-AT-V2.2.2.0 |
| UART AT | 115200 baud, 8 data bit, 1 stop bit, no parity, không flow control |
| Host Firebase | `test-a2bf5-default-rtdb.asia-southeast1.firebasedatabase.app` |
| Giao thức / cổng | HTTPS qua kết nối `SSL`, cổng `443` |
| Mã thiết bị | `door-01` |
| Xác thực hiện tại | Database cho phép đọc/ghi công khai, không cần token |
| Website local | `http://127.0.0.1:8080` |

Ngày 07/12/2026, người dùng đã thử gửi UID `DEADBEEF` qua ESP và nhận `HTTP/1.1 200 OK` cùng JSON trả về. Đây là bằng chứng đường ESP → Firebase đã ghi thành công bản ghi thử. Các tình huống khác vẫn cần kiểm tra trên phần cứng thực tế.

## 2. Điều kiện trước khi thử

- Module ESP8266 rời dùng nguồn 3,3 V ổn định, khả năng cấp ít nhất 500 mA; không đưa 5 V trực tiếp vào VCC/3V3.
- UART dùng mức 3,3 V và các thiết bị nối GND chung.
- ESP chạy firmware AT, có Wi-Fi 2,4 GHz và truy cập Internet.
- Khi thử thủ công qua USB–UART, tạm ngắt TX/RX giữa ESP và STM32. Không để hai bộ phát cùng điều khiển chân RX của ESP.
- Terminal gửi lệnh AT với kết thúc dòng **CRLF** (`\r\n`).
- Sau khi gửi mỗi lệnh, chờ phản hồi hoặc timeout rồi mới gửi tiếp.

Khi chạy firmware STM32 đã build:

| Kết nối | Chân STM32 |
| --- | --- |
| ESP RX | PA2 / USART2 TX |
| ESP TX | PA3 / USART2 RX |
| Terminal máy tính | PA9/PA10 / USART1 |
| Keypad R2/R3 | PA11/PA12 |

Terminal USART1 của firmware không phải cầu chuyển tiếp AT tới ESP. Các lệnh dưới đây được gửi trực tiếp đến UART AT của ESP khi thử thủ công; task mạng sẽ thực hiện chúng khi chạy tự động.

## 3. Kiểm tra UART và firmware

### Kiểm tra ESP có phản hồi

```text
AT
```

Mong đợi:

```text
OK
```

Nếu không phản hồi, kiểm tra nguồn, chân boot, GND, TX/RX, cổng COM, baudrate và CRLF trước khi thử mạng.

### Xem phiên bản

```text
AT+GMR
```

ESP trả thông tin phiên bản AT/SDK. Đối chiếu đúng firmware đang sử dụng; tên file firmware không đủ để xác nhận chương trình đã nạp thành công.

### Kiểm tra và lưu cấu hình UART

```text
AT+UART_CUR?
AT+UART_DEF?
```

Cấu hình phù hợp với STM32:

```text
+UART_CUR:115200,8,1,0,0
```

Nếu cần đặt và lưu cấu hình qua lần mất nguồn:

```text
AT+UART_DEF=115200,8,1,0,0
```

`UART_CUR` là cấu hình hiện tại; `UART_DEF` được lưu. Nếu thay baudrate khác giá trị terminal đang dùng, phải đổi terminal theo baudrate mới.

## 4. Kiểm tra, lưu và tự kết nối Wi-Fi

### Xem mạng đang kết nối và IP

```text
AT+CWJAP?
AT+CIFSR
```

Phải thấy SSID đúng và địa chỉ `STAIP` hợp lệ. Chỉ có IP chưa chứng minh Internet hoặc HTTPS tới Firebase hoạt động.

### Cấu hình một lần khi chưa lưu Wi-Fi

```text
AT+SYSSTORE=1
AT+CWMODE=1
AT+CWAUTOCONN=1
AT+CWJAP="TEN_WIFI","MAT_KHAU_WIFI"
```

Thay SSID/mật khẩu trước khi gửi; không gửi nguyên các chuỗi mẫu. Nếu tên hoặc mật khẩu có dấu nháy, dấu phẩy hoặc dấu gạch chéo ngược, xem quy tắc escape trong tài liệu AT.

Kết nối thành công thường có:

```text
WIFI CONNECTED
WIFI GOT IP
OK
```

`SYSSTORE=1` cho phép lưu các cấu hình liên quan vào Flash; `CWAUTOCONN=1` bật tự kết nối khi cấp nguồn. Kiểm chứng bằng cách tắt/bật nguồn, chờ kết nối lại rồi dùng `AT+CWJAP?` và `AT+CIFSR`. Không cần gửi lại mật khẩu ở mỗi heartbeat.

Firmware STM32 hiện sử dụng Wi-Fi đã được ESP lưu; chưa tự nhập SSID/mật khẩu bằng `AT+CWJAP`.

## 5. Các lệnh chuẩn bị trước mỗi phiên gửi HTTP

Gửi lần lượt, mỗi lệnh phải trả `OK`:

```text
ATE0
AT+CIPMODE=0
AT+CIPMUX=0
AT+CIPRECVMODE=0
AT+CIPDINFO=0
```

| Lệnh | Mục đích |
| --- | --- |
| `ATE0` | Tắt echo lệnh, giúp parser phân biệt phản hồi |
| `AT+CIPMODE=0` | Chế độ truyền bình thường, không dùng passthrough |
| `AT+CIPMUX=0` | Dùng một kết nối; không thêm link ID vào CIPSEND |
| `AT+CIPRECVMODE=0` | Nhận dữ liệu chủ động qua thông báo `+IPD` |
| `AT+CIPDINFO=0` | Giữ định dạng nhận đơn giản, không kèm địa chỉ peer |

Nếu có socket cũ, đóng trước:

```text
AT+CIPCLOSE
```

Lệnh đóng có thể trả `ERROR` nếu không có socket hoặc server đã đóng; trường hợp này không đồng nghĩa Wi-Fi bị lỗi.

## 6. Mở HTTPS tới Firebase

Đặt tên server cho TLS SNI:

```text
AT+CIPSSLCSNI="test-a2bf5-default-rtdb.asia-southeast1.firebasedatabase.app"
```

Mở kết nối:

```text
AT+CIPSTART="SSL","test-a2bf5-default-rtdb.asia-southeast1.firebasedatabase.app",443
```

Mong đợi:

```text
CONNECT
OK
```

Trong firmware hiện tại, thời gian chờ kết nối là tối đa 30 giây. Nếu lệnh lỗi, kiểm tra Wi-Fi/Internet, DNS, SNI, socket cũ và cấu hình TLS của module. Không tự chuyển sang HTTP không mã hóa để che lỗi HTTPS.

## 7. Cách tạo HTTP request đúng số byte

Sau khi kết nối SSL thành công:

```text
AT+CIPSEND=N
```

`N` là số byte của **toàn bộ HTTP request**, gồm request line, headers, dòng trống và JSON body. ESP trả:

```text
OK
>
```

Chỉ khi thấy `>` mới gửi đúng `N` byte. Không gửi thêm CRLF sau body nếu chưa tính chúng vào độ dài.

Hai độ dài cần phân biệt:

| Trường | Cách tính |
| --- | --- |
| HTTP `Content-Length` | Số byte UTF-8 của JSON body |
| `AT+CIPSEND=N` | Số byte UTF-8 của cả HTTP request |

Các dòng HTTP kết thúc bằng CRLF; giữa headers và body có `\r\n\r\n`. Không tính ký tự kết thúc chuỗi C `\0` vào dữ liệu gửi. ESP8266 AT giới hạn CIPSEND ở chế độ này là 2048 byte/lần; driver STM32 hiện giới hạn request 640 byte.

Ví dụ nguyên tắc tính trong C:

```c
int length = snprintf(request, sizeof(request),
    "PUT /duong-dan.json HTTP/1.1\r\n"
    "Host: test-a2bf5-default-rtdb.asia-southeast1.firebasedatabase.app\r\n"
    "Content-Type: application/json\r\n"
    "Content-Length: %u\r\n"
    "Connection: close\r\n\r\n%s",
    (unsigned)strlen(body), body);

if (length < 0 || (size_t)length >= sizeof(request)) {
    /* Buffer khong du: khong gui request bi cat. */
}
/* Gui AT+CIPSEND=<length>, cho '>', roi gui length byte. */
```

`strlen` đếm byte của chuỗi C; nếu dữ liệu chứa tiếng Việt, phải bảo đảm chuỗi được mã hóa UTF-8. Tên có nháy, dấu gạch chéo ngược hoặc ký tự điều khiển phải được escape theo JSON trước khi tính độ dài.

## 8. Bài thử UID đã xác nhận thành công

File cùng thư mục: [esp-test-uid.http](esp-test-uid.http).

| Thuộc tính | Giá trị chính xác của file hiện tại |
| --- | --- |
| HTTP method | `PUT` |
| Đích | `/accessControl/events/door-01/manual-at-001.json` |
| JSON body | 131 byte |
| Toàn bộ request | 336 byte, CRLF, không BOM, không có newline cuối |

Sau bước mở SSL, gửi:

```text
AT+CIPSEND=336
```

Khi xuất hiện `>`, dùng chức năng **Send file dạng raw/binary** của terminal để gửi nội dung file `esp-test-uid.http`. Không gõ đường dẫn file vào ESP. Không dùng chế độ tự thêm newline hoặc gửi từng dòng có sửa nội dung.

Body của file:

```json
{"timestamp":{".sv":"timestamp"},"type":"access_denied","uid":"DEADBEEF","name":"TEST AT","direction":"unknown","reason":"TEST AT"}
```

Mong đợi `SEND OK`, sau đó có `HTTP/1.1 200 OK` trong `+IPD`. Trên website, chọn **Dữ liệu thật → Lịch sử truy cập → Hôm nay**, bỏ bộ lọc tìm kiếm nếu có. Dòng `TEST AT / DEADBEEF / Thẻ bị từ chối` phải xuất hiện.

Gửi lại cùng file sẽ cập nhật cùng bản ghi `manual-at-001`, không tăng số bản ghi. Muốn tạo lượt khác, đổi thành `manual-at-002`; nếu thay đổi độ dài hoặc nội dung khác, tính lại số byte. Bài thử này chỉ ghi lịch sử; muốn thiết bị Online cần cập nhật heartbeat.

## 9. Gửi heartbeat để web hiện Online

Đích HTTP:

```text
PUT /accessControl/devices/door-01.json HTTP/1.1
```

JSON body ví dụ để thử thủ công:

```json
{"name":"Cua chinh","lastSeen":{".sv":"timestamp"},"lockOutput":"unknown","lockUpdatedAt":{".sv":"timestamp"}}
```

Tạo request với Host, Content-Type, Content-Length và Connection như mục 7. Tính lại CIPSEND cho request này; **không dùng số 336 của bài thử UID**.

`{ ".sv": "timestamp" }` được Firebase đổi thành Unix milliseconds tại server. Firmware gửi heartbeat khoảng 15 giây sau lần thành công; web báo Offline khi không có heartbeat mới quá 45 giây.

`lockOutput` là đầu ra điều khiển, không phải cảm biến cửa. Thử thủ công dùng `unknown`; firmware thực tế lấy mẫu PB15 để gửi `on` hoặc `off`.

## 10. Gói gửi UID tự động trong firmware STM32 hiện tại

Firmware dùng cùng chuỗi lệnh AT, nhưng với mỗi lượt quẹt sẽ gửi **multi-path PATCH** để ghi log và heartbeat trong một HTTP request:

```text
PATCH /accessControl.json HTTP/1.1
```

Body minh họa:

```json
{
  "events/door-01/ID_SU_KIEN": {
    "timestamp": {".sv": "timestamp"},
    "type": "access_granted",
    "uid": "A125E500",
    "name": "Nguoi dung 01",
    "direction": "unknown",
    "reason": "",
    "timeSource": "server"
  },
  "devices/door-01": {
    "name": "Cua chinh",
    "lastSeen": {".sv": "timestamp"},
    "lockOutput": "on",
    "lockUpdatedAt": {".sv": "timestamp"}
  }
}
```

Đây là ví dụ trình bày dễ đọc, không có số byte cố định. Firmware tự tạo JSON gọn và tính số byte.

- Với RTC hoạt động, `timestamp` là **thời điểm quẹt**, số Unix milliseconds, và `timeSource` là `rtc`.
- RTC được giả định lưu giờ Việt Nam UTC+7; cấu hình trong `network_config.h` chuyển sang UTC trước khi gửi.
- Nếu RTC lỗi, dùng server timestamp lúc upload và đánh dấu `timeSource: server`; không coi đó là thời điểm quẹt khi đã chờ offline lâu.
- Thẻ bị từ chối có `type: access_denied` và lý do, như thẻ chưa đăng ký hoặc UID không được hỗ trợ.
- ID giữ nguyên khi retry trong phiên chạy; queue RAM giữ tối đa 4 lượt, chỉ bỏ lượt đã có HTTP 200. Reset làm mất queue RAM; queue đầy có log báo rõ.
- Chưa gửi `openedAt` gắn với từng lượt mở khóa, sự kiện nút mở khóa hoặc đồng bộ danh sách thẻ.

Không dùng PUT vào toàn bộ `/accessControl.json` để ghi một lượt quẹt vì có thể thay thế dữ liệu khác. PATCH với các đường dẫn con cập nhật đúng các vị trí đã chỉ định.

## 11. Đọc phản hồi và xử lý lỗi

| Phản hồi | Ý nghĩa / cách xử lý |
| --- | --- |
| `OK` | Lệnh AT hiện tại được chấp nhận; chưa đồng nghĩa Firebase nhận dữ liệu |
| `>` | ESP sẵn sàng nhận đúng số byte đã khai báo |
| `SEND OK` | ESP gửi dữ liệu thành công ở mức truyền socket; vẫn phải chờ HTTP |
| `+IPD,<length>:...` | Dữ liệu từ server; `<length>` là độ dài payload của thông báo này |
| `HTTP/1.1 200 OK` | Firebase xác nhận yêu cầu ghi thành công |
| `HTTP 400` | Kiểm tra JSON, đường dẫn, nội dung request và thông báo lỗi trong body |
| `HTTP 401/403` | Kiểm tra đúng database và quyền truy cập; không phải lỗi hiển thị web |
| `ERROR`, `FAIL`, `SEND FAIL` | Kiểm tra bước AT đang thực hiện và trạng thái kết nối |
| `CLOSED` sau HTTP 200 | Bình thường khi request dùng `Connection: close` |
| Hết thời gian chờ | Kiểm tra Wi-Fi, DNS, nguồn, TLS, baudrate và số byte gửi |

Phản hồi HTTP có thể bị chia thành nhiều thông báo `+IPD`. Firmware phải ghép/parse theo luồng byte, không giả định mỗi callback UART nhận đủ một dòng hoặc một response. Nội dung JSON có chữ `ERROR` không được hiểu thành lỗi AT.

Log terminal STM32 dự kiến:

```text
[ESP] USART2 READY 115200 8N1
[RFID] UID QUEUED seq=1
[ESP] SEND OK
[FIREBASE] UID HTTP 200 OK
```

`UID QUEUED` mới là đã vào hàng đợi. `UID HTTP 200 OK` mới là server xác nhận. Để kiểm tra đầy đủ tới màn hình, tiếp tục đối chiếu UID trong Firebase và website ở đúng khoảng ngày.

## 12. Tài liệu chính thức

- [ESP8266 AT: UART, firmware, SYSSTORE](https://docs.espressif.com/projects/esp-at/en/release-v2.2.0.0_esp8266/AT_Command_Set/Basic_AT_Commands.html).
- [ESP8266 AT: Wi-Fi và tự kết nối](https://docs.espressif.com/projects/esp-at/en/release-v2.2.0.0_esp8266/AT_Command_Set/Wi-Fi_AT_Commands.html).
- [ESP8266 AT: SSL, SNI, CIPSEND và IPD](https://docs.espressif.com/projects/esp-at/en/release-v2.2.0.0_esp8266/AT_Command_Set/TCP-IP_AT_Commands.html).
- [Firebase REST: PUT, multi-path PATCH và server timestamp](https://firebase.google.com/docs/database/rest/save-data).
