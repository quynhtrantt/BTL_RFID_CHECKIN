# Bài thuyết trình firmware hệ thống Access Control dùng STM32 và ESP8266

> Đối chiếu mã nguồn tại `SOFTWARE/1.SOURCE`, ngày 07/12/2026. Thời lượng gợi ý: 10–15 phút, chưa tính demo. Mỗi mục có thể dùng làm một slide; phần “Lời trình bày” là gợi ý để nói trực tiếp.

## 1. Giới thiệu đề tài

**Nội dung slide**

- Bộ kiểm soát truy cập và ghi nhận lượt quẹt thẻ RFID.
- STM32F103C8T6 xử lý nghiệp vụ, giao diện và điều khiển khóa.
- ESP8266 cung cấp kết nối Wi-Fi, truyền dữ liệu lên Firebase.
- Website theo dõi thiết bị và lịch sử truy cập.

**Lời trình bày**

“Hệ thống của em thực hiện hai nhiệm vụ chính: kiểm tra thẻ và điều khiển đầu ra khóa ngay tại thiết bị, đồng thời gửi thông tin lên website để giám sát. STM32 quyết định kết quả truy cập dựa trên dữ liệu cục bộ. ESP8266 đảm nhiệm kết nối mạng thông qua lệnh AT. Vì vậy, khi mạng gặp sự cố, việc xử lý thẻ tại thiết bị vẫn có thể tiếp tục nếu đầu đọc và bộ lưu trữ cục bộ hoạt động bình thường.”

## 2. Thành phần phần cứng và giao tiếp

| Thành phần | Vai trò và kết nối |
| --- | --- |
| STM32F103C8T6 | Bộ điều khiển chính; Flash 64 KiB, RAM 20 KiB |
| RC522 | Đọc UID thẻ RFID qua SPI |
| LCD | Hiển thị thông báo, menu; bus I²C tại PB6/PB7 |
| RTC và EEPROM | Cung cấp thời gian, lưu dữ liệu cục bộ; bus tại PB10/PB11 |
| Keypad và nút nhấn | Nhập mật khẩu, thao tác quản trị, yêu cầu mở khóa |
| Đầu ra PB15 | Điều khiển đầu ra khóa/LED mô phỏng theo phần cứng thực tế |
| ESP8266 | USART2: PA2 TX → ESP RX; ESP TX → PA3 RX |
| UART terminal | USART1 PA9/PA10, 115200 baud, 8N1 |

**Lời trình bày**

“Firmware sử dụng hai UART độc lập: USART1 dành cho terminal, USART2 giao tiếp ESP. Để dành PA2 và PA3 cho USART2, hai hàng keypad R2 và R3 được chuyển sang PA11 và PA12. Hai bus I²C được giữ nguyên. ESP và STM32 dùng chung GND; UART dùng mức logic 3,3 V. Cần cấp nguồn phù hợp và ổn định cho module ESP8266.”

## 3. Kiến trúc firmware theo lớp

```mermaid
flowchart TD
    APP["M0_APP: Control, System, Network, Command, DoorLock"]
    SYS["M1_Sys: thành phần hệ thống"]
    BSP["M2_BSP: giao tiếp phần cứng theo board"]
    DRV["M3_DRIVER: driver giao tiếp và thiết bị"]
    HW["STM32 và ngoại vi"]
    RTOS["M4_MiddleWare: FreeRTOS và thư viện"]
    APP --> BSP
    SYS --> BSP
    BSP --> DRV
    DRV --> HW
    RTOS -. lập lịch và đồng bộ .-> APP
```

**Lời trình bày**

“Mã nguồn được chia theo trách nhiệm. Lớp ứng dụng quyết định phải làm gì, BSP cung cấp thao tác phù hợp với board, còn driver thực hiện giao tiếp với phần cứng. FreeRTOS cung cấp cơ chế chạy các task và trao đổi dữ liệu. Cách tổ chức này giúp thay đổi phần giao tiếp ESP mà không phải viết lại logic kiểm tra thẻ.”

Các file nên mở khi giới thiệu code:

- `Dev/M0_APP/app_main.c`: khởi tạo và tạo task.
- `Dev/M0_APP/app_control/app_control.c`: máy trạng thái nghiệp vụ.
- `Dev/M0_APP/app_system/app_system.c`: quản lý người dùng, dữ liệu và kết quả xử lý.
- `Dev/M0_APP/app_network/`: gửi Firebase và phân tích phản hồi.
- `Dev/M3_DRIVER/COMPONENT/driver_esp/`: truyền nhận UART ESP và lưu trace.

## 4. Tổ chức 8 task FreeRTOS

| Task | Trách nhiệm |
| --- | --- |
| Button | Đọc nút, chống dội khoảng 50 ms; chuyển yêu cầu mở khóa |
| Keypad | Quét phím, cung cấp sự kiện nhập liệu |
| RFID | Đọc thẻ theo trạng thái cho phép của ứng dụng |
| Control | Điều phối màn hình, kiểm tra thẻ và menu quản trị |
| System | Theo dõi hoạt động và trạng thái phiên quản trị |
| Command | Xử lý lệnh terminal và xuất log ESP |
| DoorLock | Nhận yêu cầu qua queue, điều khiển đầu ra trong khoảng 5 giây |
| Network | Kiểm tra ESP/Wi-Fi, gửi heartbeat và sự kiện quẹt thẻ |

**Lời trình bày**

“Các task được tạo trong `App_Task()` với cùng mức ưu tiên ứng dụng là 1. Việc chờ mạng được tổ chức bằng máy trạng thái và timeout. Task khóa chờ queue hoặc hết thời gian mở, thay vì dùng vòng lặp bận. Nhờ đó, tác vụ mạng và điều khiển đầu ra khóa có thể tiến triển độc lập.”

Firmware kiểm tra kết quả tạo task bằng `configASSERT`. Task Network có stack 384 word, Command có 512 word; heap FreeRTOS được cấu hình 12 KiB. Các giá trị này cần được theo dõi thêm trên board khi mở rộng tính năng.

## 5. Máy trạng thái xử lý thẻ

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> CHECKING: Nhận thẻ và chuẩn bị dữ liệu thành công
    IDLE --> RESULT: UID chưa hỗ trợ
    CHECKING --> SHOW_USER: Tìm thấy người dùng và thời gian hợp lệ
    CHECKING --> RESULT: Thẻ lạ hoặc lỗi xử lý
    SHOW_USER --> RESULT: Sau 5 giây, thử lưu điểm danh cục bộ
    RESULT --> IDLE: Hết thời gian hiển thị
    IDLE --> MENU: Nhấn phím *
    MENU --> AUTH: Chọn chức năng quản trị
    AUTH --> ADMIN_ACTION: Xác thực thành công
    ADMIN_ACTION --> RESULT: Đăng ký, xóa thẻ hoặc đổi mật khẩu
```

Sơ đồ rút gọn: `ADMIN_ACTION` đại diện cho nhiều trạng thái cụ thể trong code. Firmware còn có `STATE_STORAGE_ERROR` và `STATE_RFID_ERROR` để thông báo lỗi và cho phép thử khởi tạo lại bằng phím `#`.

**Lời trình bày**

“Ở trạng thái chờ, khi phát hiện thẻ, chương trình lấy UID và thời gian RTC. Sau bước kiểm tra, nếu tìm thấy người dùng và dữ liệu thời gian hợp lệ, Control gửi yêu cầu mở khóa, hiển thị người dùng và đưa sự kiện vào hàng đợi mạng. Nếu thẻ không hợp lệ, hệ thống hiển thị lý do từ chối và cũng có thể gửi sự kiện bị từ chối lên web.”

**Điểm cần giải thích đúng:** Sự kiện mạng được đưa vào hàng đợi ngay sau khi kiểm tra thẻ; việc ghi bản ghi điểm danh cục bộ được thực hiện sau thời gian hiển thị người dùng. Vì vậy, `access_granted` phản ánh kết quả cho phép truy cập, không xác nhận mọi thao tác lưu EEPROM sau đó đều thành công.

## 6. Luồng dữ liệu từ thẻ đến website

```mermaid
flowchart LR
    CARD[Thẻ RFID] --> RC522
    RC522 --> RFID[Task RFID]
    RFID --> CONTROL[Task Control]
    STORE[Danh sách người dùng và RTC] --> CONTROL
    CONTROL --> LCD[LCD]
    CONTROL --> LOCK[Queue mở khóa → DoorLock → PB15]
    CONTROL --> Q[Hàng đợi sự kiện RAM: 4 lượt]
    Q --> NET[Task Network]
    NET --> ESP[ESP8266 qua UART AT]
    ESP --> FB[Firebase Realtime Database qua HTTPS]
    FB --> WEB[Website nhận cập nhật]
```

**Lời trình bày**

“Control đưa một bản sao thông tin lượt quẹt vào hàng đợi. Network xử lý hàng đợi này và gửi JSON qua ESP. Website theo dõi Firebase để cập nhật giao diện; STM32 không gửi trực tiếp tới trình duyệt. Lượt quẹt ở menu đăng ký không được ghi thành một lượt truy cập thông thường.”

## 7. Khởi động và kiểm tra kết nối ESP

Trình tự hiện tại:

1. Chờ khoảng 2 giây sau khởi tạo.
2. Gửi `AT`, chờ `OK` để xác minh giao tiếp UART.
3. Gửi `ATE0` để tắt echo.
4. Gửi `AT+CWJAP?` để truy vấn AP đang kết nối.
5. Gửi `AT+CIFSR` để kiểm tra IP station khác `0.0.0.0`.
6. Gửi `AT+CIPSTATUS` để kiểm tra trạng thái mạng.
7. Cấu hình kết nối đơn, chế độ nhận dữ liệu và SNI.
8. Mở SSL tới Firebase, cổng 443.

**Lời trình bày**

“Firmware phân biệt rõ UART hoạt động và Wi-Fi hoạt động. Nhận `OK` từ lệnh AT chỉ chứng minh ESP đã phản hồi. Sau đó cần kiểm tra AP và IP trước khi gửi Firebase. ESP phải có cấu hình Wi-Fi đã lưu và tự kết nối; STM32 hiện chưa gửi SSID hay mật khẩu. Nếu kiểm tra chưa đạt, chương trình thử lại sau 5 giây. Kiểm tra Wi-Fi nội bộ thành công cũng chưa chứng minh có Internet; bước SSL và HTTP sẽ xác minh tiếp.”

## 8. Dữ liệu gửi Firebase

### Heartbeat

- Gửi tới `accessControl/devices/door-01` bằng HTTP PUT.
- Gồm `name`, `lastSeen`, `lockOutput`, `lockUpdatedAt`.
- Gửi lại khoảng 15 giây sau lần gửi thành công.
- Website dùng độ mới của dữ liệu để đánh giá Online/Offline, ngưỡng hiện tại khoảng 45 giây.

### Sự kiện quẹt thẻ

- HTTP PATCH tới `/accessControl.json`, cập nhật sự kiện và heartbeat cùng request.
- Sự kiện nằm tại `accessControl/events/door-01/<id>`.
- Gồm UID, tên nếu tìm thấy, kết quả, lý do, thời gian và nguồn thời gian.

Ví dụ phần dữ liệu một sự kiện, rút gọn khỏi request thực tế:

```json
{
  "uid": "A525E500",
  "name": "Tran Quynh",
  "type": "access_granted",
  "direction": "unknown",
  "reason": "",
  "timestamp": 1796632790699,
  "timeSource": "rtc"
}
```

**Lời trình bày**

“Thẻ được chấp nhận dùng loại `access_granted`; thẻ bị từ chối dùng `access_denied`. Thời gian RTC đang được hiểu là giờ Việt Nam, chuyển sang Unix millisecond trước khi gửi. Khi không có thời gian RTC hợp lệ, dữ liệu dùng timestamp của Firebase và đánh dấu nguồn `server`. Trong trường hợp đó, thời gian là lúc upload, không phải thời điểm quẹt chính xác. Trường `direction` hiện là `unknown` vì firmware chưa xác định chiều vào hoặc ra.”

## 9. Máy trạng thái mạng và cơ chế gửi lại

```mermaid
stateDiagram-v2
    [*] --> BOOT
    BOOT --> SETUP
    SETUP --> CLOSE: AT và kiểm tra Wi-Fi thành công
    CLOSE --> CONNECT
    CONNECT --> SEND_LENGTH: SSL kết nối thành công
    SEND_LENGTH --> SEND_PAYLOAD: ESP trả dấu >
    SEND_PAYLOAD --> WAIT_HTTP
    WAIT_HTTP --> CLOSE_SUCCESS: HTTP 200
    CLOSE_SUCCESS --> INTERVAL
    INTERVAL --> CONNECT: Có thẻ chờ hoặc đến hạn heartbeat
    SETUP --> RETRY: Lỗi hoặc timeout
    CONNECT --> RETRY: Lỗi hoặc timeout
    WAIT_HTTP --> RETRY: Lỗi hoặc timeout
    RETRY --> SETUP: Sau 5 giây
```

Đây là sơ đồ rút gọn; code tách riêng trạng thái gửi và chờ cho từng lệnh.

**Lời trình bày**

“Trước khi gửi HTTP, STM32 dùng `AT+CIPSEND` báo chính xác số byte và chờ dấu lớn hơn từ ESP. `SEND OK` cho biết ESP đã gửi dữ liệu, còn HTTP 200 mới được ứng dụng coi là Firebase xử lý thành công. Parser phân biệt dữ liệu HTTP bên trong `+IPD` với phản hồi AT bên ngoài. Khi gửi lỗi, sự kiện đầu hàng đợi vẫn được giữ lại và dùng lại ID trong lần thử tiếp theo, giúp tránh tạo bản ghi trùng trong cùng phiên chạy.”

Hàng đợi tối đa 4 lượt trong RAM. Chỉ lấy sự kiện ra khi nhận HTTP 200. Reset hoặc mất nguồn sẽ làm mất dữ liệu chưa gửi; hàng đợi đầy có thông báo riêng.

## 10. Theo dõi và chẩn đoán bằng UART terminal

Log minh họa; một phản hồi thực tế có thể bị chia thành nhiều dòng:

```text
[ESP TX] AT\r\n
[ESP RX] \r\nOK\r\n
[ESP] AT OK; UART connected
[ESP TX] AT+CWJAP?\r\n
[ESP RX] +CWJAP:...
[WIFI] AP connected; see ESP RX for SSID/RSSI
[WIFI] IP OK; see ESP RX for station IP
[WIFI] READY status=2; starting Firebase
[RFID] UID QUEUED seq=1
[ESP TX] AT+CIPSEND=...
[ESP TX] PATCH /accessControl.json ...
[ESP RX] ...HTTP/1.1 200 OK...
[FIREBASE] UID HTTP 200 OK
```

**Lời trình bày**

“Tiền tố TX là dữ liệu STM32 chuẩn bị truyền sang ESP, RX là dữ liệu driver nhận từ ESP. Log chứa cả lệnh AT, HTTP header và JSON. Mỗi khối tối đa 32 byte gốc; ký tự xuống dòng được viết thành `\r`, `\n`, byte khó đọc thành `\xNN`. Trace được lưu vào buffer rồi task Command xuất ra, không in chuỗi dài trong ngắt UART. Log TX không tự chứng minh ESP đã nhận đủ dữ liệu.”

Các dấu hiệu cần nhớ:

| Log | Cách giải thích |
| --- | --- |
| `TIMEOUT stage=2 cmd=0 rx=0` | Không nhận byte phản hồi cho AT trong thời gian chờ; kiểm tra dây, nguồn, baud |
| `WIFI NOT READY` | Chưa vượt qua bước kiểm tra AP/IP/trạng thái mạng |
| `RX ERR` | Lỗi nhận UART hoặc tràn FIFO; xem bitmask `uart` |
| `ESP TRACE LOST` | Buffer log không giữ được toàn bộ dữ liệu; có số byte thiếu |
| `UID QUEUED` | Sự kiện mới vào hàng đợi, chưa xác nhận upload |
| `UID HTTP 200 OK` | Sự kiện đã được Firebase xử lý thành công theo phản hồi HTTP |

Các lệnh `HELP`, `USERS`, `LOGS`, `TIME` vẫn dùng terminal USART1. Log ESP có thể xuất hiện giữa các dòng trả lời lệnh.

## 11. Kịch bản demo trước lớp

1. **Chuẩn bị:** nạp firmware mới, kiểm tra dây ESP/keypad, mở terminal 115200 8N1 và website ở chế độ dữ liệu thật.
2. **Khởi động:** reset STM32; chỉ ra lệnh AT, phản hồi OK, thông tin Wi-Fi và IP.
3. **Heartbeat:** chờ HTTP 200, quan sát trạng thái Online trên website.
4. **Thẻ hợp lệ:** quẹt ở màn hình chờ; quan sát LCD, đầu ra khóa khoảng 5 giây, `UID QUEUED`, JSON TX và `UID HTTP 200 OK`.
5. **Đối chiếu:** mở lịch sử web, so sánh UID, tên, kết quả và thời gian với terminal.
6. **Thẻ chưa đăng ký:** quan sát thông báo từ chối và sự kiện `access_denied`; không có yêu cầu mở khóa từ lượt thẻ này.
7. **Mất mạng nếu có thời gian:** tắt điểm phát Wi-Fi, quan sát retry; bật lại và xem sự kiện trong hàng đợi được gửi tiếp. Không reset nếu muốn giữ hàng đợi RAM.

**Lời dẫn demo:** “Em sẽ lần lượt chứng minh ba bước: thiết bị đọc và xử lý được thẻ; STM32 trao đổi được với ESP; Firebase nhận dữ liệu và website cập nhật đúng lượt quẹt.”

## 12. Kết quả, giới hạn và hướng phát triển

**Đã có trong firmware:** đọc thẻ, tra cứu người dùng, menu đăng ký/xóa/đổi mật khẩu, ghi nhận cục bộ, yêu cầu mở khóa, heartbeat, upload kết quả quẹt và log UART hai chiều.

**Giới hạn hiện tại:**

- Luồng đăng ký và chấp nhận thẻ hiện dành cho UID 4 byte; UID khác được xử lý theo nhánh chưa hỗ trợ.
- Chưa đồng bộ toàn bộ người dùng lên Firebase, chưa nhận lệnh quản trị từ web.
- Nút mở khóa hoạt động cục bộ nhưng chưa gửi sự kiện `button_open` lên mạng.
- PB15 phản ánh đầu ra điều khiển, chưa phải cảm biến xác nhận cánh cửa đã mở hay đóng; trạng thái upload được lấy mẫu khi tạo request.
- Hàng đợi upload nằm trong RAM; chưa có cơ chế lưu offline bền vững.
- Quyền Firebase hiện theo cấu hình đọc/ghi công khai phục vụ demo; chưa có xác thực riêng cho thiết bị.

**Kiểm chứng đã thực hiện:** build Debug/Release thành công; test C giả lập kiểm tra parser, Wi-Fi chưa sẵn sàng, timeout/retry, HTTP, hàng đợi, timestamp và trace. Đây là kiểm chứng phần mềm; cần ghi nhận kết quả trên board cho nguồn, timing UART, TLS và toàn bộ demo thực tế.

**Lời kết**

“Firmware đã tạo được luồng từ thẻ RFID đến quyết định truy cập tại STM32, sau đó gửi kết quả qua ESP8266 lên Firebase để website giám sát. Điểm chính của thiết kế là phân lớp, chia task, điều khiển bằng máy trạng thái và có log hai chiều để chẩn đoán. Hướng phát triển tiếp theo là bổ sung cảm biến cửa, hàng đợi offline bền vững, xác thực thiết bị và đồng bộ quản trị với website.”

## 13. Câu hỏi phản biện thường gặp

**Vì sao dùng cả STM32 và ESP8266?** STM32 xử lý ngoại vi và nghiệp vụ cục bộ; ESP cung cấp Wi-Fi/SSL bằng AT. Firmware hiện sử dụng cách phân chia này để giữ logic trên STM32.

**Mất Wi-Fi có mở khóa được không?** Việc mở khóa dựa trên xử lý cục bộ, không cần chờ Firebase; vẫn phụ thuộc đầu đọc, RTC, bộ lưu trữ và phần cứng hoạt động bình thường.

**Vì sao SEND OK chưa đủ?** Đó là phản hồi của ESP về gửi dữ liệu. Ứng dụng còn cần HTTP 200 từ Firebase để xác nhận request thành công.

**Quẹt thẻ có đồng nghĩa người dùng đã đi qua cửa không?** Không. Sự kiện ghi kết quả xử lý thẻ; hiện chưa có cảm biến để xác nhận người đi qua hoặc chiều di chuyển.

**Gửi lại có bị trùng không?** Trong cùng phiên chạy, retry dùng lại ID và chỉ xóa khỏi queue khi HTTP 200. Chưa có bộ đếm boot bền vững để bảo đảm tuyệt đối qua mọi tình huống reset và RTC lỗi.

**Firebase và log EEPROM có luôn giống nhau không?** Không. Hai luồng ghi độc lập về thời điểm và cách xử lý lỗi; bản ghi mạng phản ánh kết quả truy cập, trong khi bản ghi cục bộ có thể gặp lỗi lưu riêng.

## Tài liệu đối chiếu

- [Hướng dẫn firmware và kiểm thử](../SOFTWARE/1.SOURCE/Dev/M0_APP/app_network/README.md).
- [Các lệnh AT gửi Firebase](HUONG_DAN_AT_GUI_FIREBASE.md).
- [Yêu cầu website](YEU_CAU_WEBSITE_ACCESS_CONTROL.md).
- [ESP8266 Wi-Fi AT Commands](https://docs.espressif.com/projects/esp-at/en/release-v2.2.0.0_esp8266/AT_Command_Set/Wi-Fi_AT_Commands.html).
- [ESP8266 TCP/IP AT Commands](https://docs.espressif.com/projects/esp-at/en/release-v2.2.0.0_esp8266/AT_Command_Set/TCP-IP_AT_Commands.html).
