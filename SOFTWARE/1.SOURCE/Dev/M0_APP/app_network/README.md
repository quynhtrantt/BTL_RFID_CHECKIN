# Heartbeat và UID STM32 → ESP8266 AT → Firebase

Bản này gửi heartbeat và lịch sử quẹt thẻ hợp lệ/bị từ chối lên Firebase, kèm log debug trên USART1. Chưa đồng bộ toàn bộ danh sách người dùng, gửi sự kiện nút mở khóa hoặc nhận lệnh quản trị web.

## Đấu dây trước khi nạp

| Kết nối | Chân STM32 |
| --- | --- |
| ESP RX | PA2 / USART2 TX |
| ESP TX | PA3 / USART2 RX |
| ESP GND | Chung GND STM32 |
| Keypad R2 | Chuyển PA2 → PA11 |
| Keypad R3 | Chuyển PA3 → PA12 |
| Terminal | Giữ USART1 PA9/PA10, 115200 8N1 |
| LCD và RTC/EEPROM | Giữ nguyên cả hai bus I²C |

Tắt nguồn khi chuyển dây. UART ESP dùng mức 3,3 V; cấp nguồn phù hợp với module/board ESP đang sử dụng. PA11/PA12 được dùng cho keypad nên không dùng USB STM32 trên hai chân này.

## Hoạt động

ESP phải dùng firmware ESP-WROOM-02-AT-V2.2.2.0, UART AT 115200 8N1 và đã kết nối/tự kết nối lại Wi-Fi đã lưu. Firmware STM32 không chứa SSID/mật khẩu và không thực hiện `AT+CWJAP` trong bản này.

Task `Network` chờ 2 giây, gửi `AT` và chỉ tiếp tục khi nhận `OK`. Sau `ATE0`, lần lượt gửi `AT+CWJAP?` (AP/SSID/RSSI), `AT+CIFSR` (IP station), `AT+CIPSTATUS` (trạng thái mạng). Phải có thông tin AP, IPv4 khác `0.0.0.0` và status 2/3/4 mới cấu hình single connection, nhận `+IPD` và SNI, rồi mở SSL tới host trong `network_config.h`. Status 4 có thể là socket cũ đã đóng; kết quả AP/IP được kiểm tra riêng trước đó. Nếu chưa sẵn sàng, báo `WIFI NOT READY` và kiểm tra lại sau 5 giây. Các truy vấn chỉ kiểm tra mạng nội bộ; kết nối SSL/HTTP sau đó mới xác minh đường tới Firebase.

Sau khi ESP trả dấu `>`, STM32 gửi HTTP PUT đúng số byte. Chỉ HTTP 200 được ghi nhận thành công; SEND OK không được coi là đã lưu Firebase.

Log khởi động có thêm các dòng sau, xen với toàn bộ TX/RX thô:

```text
[ESP] AT OK; UART connected
[WIFI] AP connected; see ESP RX for SSID/RSSI
[WIFI] IP OK; see ESP RX for station IP
[WIFI] READY status=2; starting Firebase
```

Đích hiện tại:

```text
https://test-a2bf5-default-rtdb.asia-southeast1.firebasedatabase.app
/accessControl/devices/door-01.json
```

Heartbeat chứa tên thiết bị, `lastSeen`, `lockUpdatedAt` bằng server timestamp và giá trị đầu ra PB15 hiện tại (`on`/`off`). Không cần token khi database cho phép ghi công khai như yêu cầu hiện tại. Khoảng gửi là 15 giây sau lần thành công; timeout/lỗi thì thử lại sau 5 giây. Trạng thái PB15 được lấy mẫu khi tạo request, chưa phải báo thay đổi cửa tức thời.

Khi thẻ được xử lý ở màn hình chờ, Control đưa UID vào hàng đợi và tiếp tục mở khóa/hiển thị bình thường. Task mạng ưu tiên gửi sự kiện đang chờ bằng một multi-path PATCH tới `/accessControl.json`: ghi `events/door-01/<id>` và cập nhật heartbeat cùng request. Dữ liệu có UID HEX, tên nếu tìm thấy, `access_granted`/`access_denied`, thời gian và lý do từ chối. Không ghi lại các lượt thẻ trong menu đăng ký thành lượt truy cập; khi UI đang bận hiển thị kết quả thì cơ chế nhận thẻ vẫn giữ như firmware cũ.

Thời gian quẹt lấy từ RTC, mặc định RTC lưu giờ Việt Nam UTC+7; `NETWORK_RTC_UTC_OFFSET_SECONDS` chuyển sang Unix ms trước khi gửi. Nếu RTC của bạn lưu UTC, đổi cấu hình này thành 0. Dùng terminal `TIME` kiểm tra ngày/giờ; nếu ngày RTC sai, log có thể nằm ngoài bộ lọc “Hôm nay”. Khi RTC lỗi, dùng thời gian server lúc upload và đánh dấu `timeSource: server` thay vì giả định đó là thời điểm quẹt.

Hàng đợi giữ tối đa 4 lượt, chỉ bỏ lượt đầu khi có HTTP 200. Retry dùng lại ID đang gửi để tránh nhân đôi trong phiên chạy. Hàng đợi và sequence nằm trong RAM, mất khi reset; không phải bộ lưu offline bền vững. Khi đầy, báo `QUEUE FULL` và không chặn xử lý cửa. ID có bộ phân biệt boot, thời gian RTC và sequence; chưa có bộ đếm boot bền vững cho trường hợp RTC hỏng và mất nguồn liên tục.

Terminal mong đợi:

```text
[ESP] USART2 READY 115200 8N1
[ESP] SEND OK
[FIREBASE] HTTP 200 OK
[RFID] UID QUEUED seq=1
[ESP] SEND OK
[FIREBASE] UID HTTP 200 OK
```

Khi lỗi có `[ESP] ERR stage=...`, `TIMEOUT`, `RX ERR` hoặc `[FIREBASE] HTTP <code> ERR`. Stage 2: chờ cấu hình AT; 6: kết nối SSL; 8: chờ dấu `>`; 10: chờ HTTP.

### Theo dõi toàn bộ UART ESP

USART1 xuất thêm dữ liệu hai chiều, gồm lệnh AT, HTTP header, JSON và phản hồi ESP:

```text
[ESP TX] AT\r\n
[ESP RX] \r\nOK\r\n
[ESP TX] ATE0\r\n
[ESP RX] \r\nOK\r\n
```

`TX` là dữ liệu STM32 chuẩn bị truyền cho ESP; không chứng minh ESP đã nhận. `RX` là từng byte driver nhận từ ESP, kể cả echo, thông báo Wi-Fi, `+IPD` và dữ liệu lỗi. Ký tự điều khiển được hiển thị thành `\r`, `\n`, `\t`; byte không in được thành `\xNN`, dấu gạch chéo ngược thành `\\`. Request dài được chia thành nhiều dòng cùng tiền tố, mỗi dòng tối đa 32 byte gốc; ghép phần nội dung theo thứ tự để xem toàn bộ request.

Driver chỉ ghi vào buffer riêng 20 khối; task Command định dạng và gửi ra terminal, không in trong ngắt UART. Nếu buffer đầy, có dòng `[ESP TRACE LOST] TX=<số byte> RX=<số byte>` báo phần thiếu; byte bị phần cứng UART mất trước callback không thể khôi phục, xem thêm `uart` bên dưới. Việc gửi lệnh mới có thể chờ buffer log còn chỗ. Buffer TX terminal là 512 byte. `HELP`, `USERS`, `LOGS`, `TIME` vẫn dùng USART1; log ESP có thể xuất hiện giữa các dòng trả lời lệnh.

Log lỗi UART mới có thêm `cmd`, `rx` và `uart`, ví dụ:

```text
[ESP] TIMEOUT stage=2 cmd=0 rx=0 uart=0x0000
```

Ở stage 2, `cmd=0` là AT, 1 là ATE0, 2 là CWJAP?, 3 là CIFSR, 4 là CIPSTATUS, 5 là CIPMODE, 6 là CIPMUX, 7 là CIPRECVMODE, 8 là CIPDINFO, 9 là CIPSSLCSNI. `rx` đếm byte nhận từ lúc bắt đầu lệnh; `uart` là bitmask lỗi: 0x0001 parity, 0x0002 noise, 0x0004 framing, 0x0008 overrun, 0x0100 tràn FIFO phần mềm. Có thể có nhiều bit cùng lúc. Với stage khác, `cmd=0` không phải chỉ số lệnh AT.

Nếu `cmd=0 rx=0`, kiểm tra PA2 → ESP RX, ESP TX → PA3, GND chung, baud 115200, flow control tắt và keypad đã rời PA2/PA3. Nếu có byte nhận nhưng không có OK, kiểm tra nội dung phản hồi, baud, nhiễu và parser; không kết luận ngay là lỗi Wi-Fi. Có thể tạm ngắt ESP, nối USB–UART RX vào PA2 để xem STM32 có phát AT không; gửi OK CRLF từ USB–UART TX vào PA3 để xác minh chiều nhận. Không để USB–UART TX và ESP TX cùng nối PA3.

## Build và nạp

Đã cập nhật `.ioc`, Core UART2/IRQ, ánh xạ keypad và include paths trong `.cproject`. Debug và Release đều dùng tối ưu kích thước `-Os` để nằm trong Flash 64 KiB; Debug vẫn giữ thông tin debug `-g3`. Một số biến hoặc bước lệnh có thể bị trình biên dịch tối ưu khi debug. Nếu CubeIDE đang mở khi file project thay đổi, đóng/mở lại project để nạp cấu hình, rồi Clean và Build.

File nạp nằm trong `SOFTWARE/1.SOURCE/Debug/` hoặc `Release/`, tùy cấu hình đã build: `BTL_RFID_CHECKIN.hex` hoặc `.elf`. Cả hai cấu hình đã bật xuất Intel HEX. Chọn đúng ELF vừa build trong cấu hình debug/run.

Heap FreeRTOS tăng từ 10 lên 12 KiB; kiểm tra kết quả tạo task bằng `configASSERT`. Task mạng có stack 384 word, buffer UART2 riêng, truyền/nhận bằng interrupt và máy trạng thái chạy mỗi 5 ms. RAM của chip chỉ 20 KiB, nên cần đo stack/heap trên board trước khi thêm chức năng lớn.

## Kiểm tra

Các test C chạy trực tiếp module parser và task mạng với UART giả lập:

```powershell
python SOFTWARE/1.SOURCE/validation/network/run.py
```

Cần Python, MSVC Build Tools và Windows SDK đã có trên máy. Test gồm HTTP bị chia nhiều `+IPD`, cách ly body khỏi token AT, Content-Length/CIPSEND, heartbeat lặp, HTTP lỗi, timeout/retry, lỗi RX, UID hợp lệ/bị từ chối, escape JSON, đổi giờ UTC+7, hàng đợi đầy và giữ nguyên ID khi retry. Các HTTP body giả lập được kiểm tra lại bằng JSON parser thực. Test trace kiểm tra đủ 640 byte TX/RX, thứ tự hai chiều, vòng buffer, báo tràn và định dạng byte điều khiển/nhị phân.

Sau khi nạp thật: kiểm tra keypad, thử HELP/USERS/TIME trên terminal, chờ HTTP 200 và mở web ở chế độ dữ liệu thật. Quẹt thẻ ở màn hình chờ, kiểm tra `UID HTTP 200 OK` và UID mới trong “Lịch sử truy cập”. Firebase có `accessControl/devices/door-01` và `accessControl/events/door-01`; web Online khi có heartbeat hoặc lượt quẹt mới được upload. Tắt ESP và chờ hơn 45 giây để kiểm tra Offline. Chưa xác minh TLS, timing UART, nguồn hoặc ngoại vi trên board trong lần build bằng phần mềm này.

Tham khảo [ESP8266 AT TCP/IP](https://docs.espressif.com/projects/esp-at/en/release-v2.2.0.0_esp8266/AT_Command_Set/TCP-IP_AT_Commands.html).

Các truy vấn kết nối Wi-Fi theo [ESP8266 AT Wi-Fi](https://docs.espressif.com/projects/esp-at/en/release-v2.2.0.0_esp8266/AT_Command_Set/Wi-Fi_AT_Commands.html). Kiểm thử giả lập gồm không có AP, IP bằng 0, status mất kết nối và phục hồi; các trường hợp này phải chặn SSL/upload tới khi kiểm tra lại thành công.
