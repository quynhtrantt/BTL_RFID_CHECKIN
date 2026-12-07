# Các tính năng hiện tại

“Đã hỗ trợ” ở đây nghĩa là chức năng có mã thực hiện và được nối vào đường chạy `App_Task()`; chưa có kết quả kiểm thử phần cứng mới trong lần phân tích này.

## 1. Ma trận chức năng

| Chức năng | Hành vi đang được hỗ trợ | Giới hạn / bằng chứng |
| --- | --- | --- |
| Đọc RFID | RC522 đọc UID theo từng bước; lọc lặp khi giữ nguyên thẻ | Driver có cascade, nhưng `App_System_CardSupported()` chỉ nhận UID **4 byte** |
| Kiểm tra thẻ | Tra database, lấy tên và đọc thời gian RTC | Không tìm thấy hoặc RTC lỗi thì không gửi mở khóa qua nhánh điểm danh |
| Mở khóa theo thẻ | Khi `APP_RESULT_USER_FOUND`, gửi yêu cầu mở PB15 | Thực hiện trước khi ghi log; thời gian mở 5 giây |
| Mở khóa bằng nút | Nút PB14 sau debounce gửi trực tiếp `App_DoorLock_Open()` | Không cần thẻ/mật khẩu, không tạo log điểm danh; không phụ thuộc FSM màn hình |
| Điểm danh | Sau 5 giây hiện người dùng, ghi UID, tên, thời gian, sequence | Chỉ giữ **2 log**; ghi đè bản cũ khi đầy |
| Đăng ký thẻ | Admin xác thực, quét thẻ mới, BT1 xác nhận | Tối đa **8 thẻ**; từ chối trùng UID; không có UI nhập tên |
| Xóa thẻ | Admin chọn thẻ bằng BT2, `*` yêu cầu xác thực lần nữa | Ghi cờ xóa và CRC; slot có thể được dùng lại |
| Đổi mật khẩu | Xác thực mật khẩu hiện tại, nhập mật khẩu mới | Đúng 6 chữ số; hai bank EEPROM có sequence và CRC8 |
| LCD 16×2 | Hiện prompt, UID/tên, kết quả và lỗi; che mật khẩu bằng `*` | Cache tránh ghi lại dòng không đổi; không có task LCD riêng |
| RTC | Đọc/ghi MCP79410, kiểm tra BCD/ngày và trạng thái oscillator | Năm 2000–2099; khi chưa chạy dùng `__DATE__`/`__TIME__` của bản build |
| Terminal UART | `HELP`, `USERS`, `LOGS`, `TIME` | Chỉ đọc; không có lệnh cấu hình/ghi từ UART |
| Báo lỗi / thử lại | Màn hình lỗi RFID hoặc storage; phím `#` khởi tạo lại | Không có task tự phục hồi toàn hệ thống hay watchdog được nối trong luồng đã đọc |

## 2. Điểm danh và mở khóa

1. Ở `STATE_IDLE`, RFID công bố thẻ mới; `capture_card()` chụp UID và tắt công bố thẻ mới.
2. Chờ tối thiểu 300 ms trong `STATE_CHECKING`, rồi tra database và đọc RTC.
3. Nếu hợp lệ, mở đầu ra khóa và hiển thị người dùng trong 5 giây.
4. `App_System_CommitAttendance()` ghi log với timestamp đã lấy ở bước kiểm tra, **không phải thời điểm ghi EEPROM**.
5. Nếu lưu thành công, màn hình kết quả hiện thêm 5 giây rồi quay về chờ. Các nhánh lỗi có thời lượng riêng.

!!! warning "Mở khóa không bảo đảm có log"
    Đầu ra đã được bật trước lúc lưu. Mất nguồn, lỗi EEPROM hoặc lỗi storage trong khoảng chờ có thể khiến lượt mở không có log. Đây là hành vi hiện tại, chưa phải giao dịch xác thực–lưu–mở nguyên tử.

`App_RFID_Stop()` chỉ ngăn phát sinh sự kiện thẻ mới; task vẫn tiếp tục gọi driver để đọc và cập nhật trạng thái hiện diện. Giữ cùng một thẻ thường không phát sinh lại sự kiện; `present` được xóa sau ba lần driver trả `NO_CARD`, không phải sau ba vòng task bất kỳ. Đăng ký dùng `Start(true)` để cho phép đọc lại thẻ đang hiện diện.

## 3. Thao tác quản trị

| Bước | Thao tác |
| --- | --- |
| Vào menu | Từ màn hình chờ, bấm `*` |
| Chọn đăng ký | BT1 → nhập mật khẩu hiện tại và `#` → quét thẻ mới → BT1 xác nhận |
| Chọn xóa | BT2 → nhập mật khẩu và `#` → BT2 duyệt thẻ → `*` → nhập lại mật khẩu và `#` |
| Đổi mật khẩu | `#` trong menu → mật khẩu cũ và `#` → mật khẩu mới và `#` |
| Sửa chuỗi đang nhập | `*` xóa toàn bộ chuỗi; không phải xóa một ký tự |
| Xác nhận mật khẩu | `#`; thiếu, thừa hoặc không đúng 6 số được xem là không hợp lệ |

Admin hết hạn sau 5 giây không có hoạt động keypad. `enter()` đặt lại mốc thời gian mỗi khi đổi trạng thái; BT2 duyệt thẻ cũng gọi `enter()`. Tuy nhiên, task system chỉ theo dõi bộ đếm **keypad**, không đếm mọi thao tác RFID/nút nhấn. Quá hạn trong lúc chờ thẻ hoặc xác nhận sẽ quay về chờ.

Mật khẩu mặc định do `App_System_InitDB()` tạo là `123456`. Việc khởi tạo lại database không xảy ra vô điều kiện: mã kiểm tra các bank mật khẩu, bản ghi còn hợp lệ và trạng thái vùng nhớ trước khi quyết định tạo mới.

## 4. Người dùng và tên hiển thị

Database có 8 slot, mỗi slot 7 byte. Tên không được lưu thành chuỗi trong slot người dùng; metadata chứa chỉ số vào bảng `configured_users[]` trong firmware. Ba UID mẫu được tự thêm khi vùng user và log từ byte 16 trở đi đều là `0xFF`.

`APP_NAME_SIZE = 12`: tên có tối đa 11 byte nội dung và ký tự kết thúc. Thẻ đăng ký ngoài bảng cấu hình không có tên riêng và được hiển thị bằng nhãn “The khong ten”. Muốn thay tên hiện tại phải sửa bảng cấu hình và build lại; chưa có lệnh đổi tên từ keypad/UART.

## 5. Giao tiếp UART

Cấu hình terminal: **115200 baud, 8 data bit, no parity, 1 stop bit**. Gửi từng dòng kết thúc bằng CR hoặc LF:

```text
HELP
USERS
LOGS
TIME
```

Parser bỏ khoảng trắng/tab ở hai đầu, chuyển chữ thường thành chữ hoa, hỗ trợ backspace và DEL. Buffer dòng 128 byte chứa tối đa 127 ký tự nội dung; mỗi lượt task xử lý tối đa 64 byte RX. Dòng quá dài, ký tự không hợp lệ, mất dữ liệu hoặc lệnh lạ trả `ERR ...`.

`USERS` và `LOGS` lấy snapshot trước khi xuất nhiều dòng, dùng khung `BEGIN` / `END`. Log được đọc mới nhất trước. Snapshot giúp tránh thay đổi dữ liệu giữa các dòng trả lời, nhưng quá trình chụp chưa có mutex bảo vệ khỏi task control đang sửa database.

RX FIFO 256 byte, TX FIFO 1024 byte, gói TX tối đa 64 byte. IRQ tiếp tục nhận khi task đang trả lời; gửi dồn nhiều dữ liệu vẫn có thể làm đầy RX FIFO. UART chưa yêu cầu xác thực để đọc tên, UID và lịch sử.

## 6. Những phần chưa được nối thành tính năng

- Không có đường gửi HTTP/Firebase/Wi-Fi trong các module ứng dụng đã đọc; các file ở ngoài `1.SOURCE` không chứng minh firmware có đồng bộ cloud.
- Chưa có phân quyền theo từng thẻ, check-in/check-out riêng, chống điểm danh trùng theo ngày hoặc lịch sử dài hạn.
- Driver có đường đọc UID nhiều độ dài và cấu trúc lưu trữ có dấu vết UID 5 byte, nhưng nhánh nghiệp vụ đang chặn mọi UID khác 4 byte.
- `BSP_Buzzer_Set()` phụ thuộc `BOARD_BUZZER_AVAILABLE`; không thấy lệnh điều khiển buzzer trong luồng ứng dụng hiện tại.
- Bảng scheduler cũ, event framework và API driver IRQ không đồng nghĩa các cơ chế đó đang chạy.

## 7. Các điểm cần kiểm tra và cải thiện

| Mức ưu tiên | Phát hiện từ mã | Tác động và hướng xử lý |
| --- | --- | --- |
| Cao | Control đọc/ghi EEPROM, Command đọc RTC qua cùng I²C mềm PB10/PB11; chưa có mutex transaction | Có thể xen START/STOP hoặc đổi SDA giữa giao dịch; serialize toàn transaction bằng mutex hoặc một task sở hữu bus |
| Cao | `card`, `new_card`, `enabled`, session và `image[]` dùng chung giữa task, không có cơ chế đồng bộ thống nhất | Có thể đọc dữ liệu giữa lúc cập nhật; dùng queue sự kiện chứa bản sao UID và quy định task sở hữu database |
| Cao | Button task xóa `event` mỗi vòng 10 ms, control chạy độc lập | Có thể bỏ lỡ nhấn BT1/BT2; latch đến khi tiêu thụ hoặc dùng queue |
| Vừa | Chỉ kiểm tra `xTaskCreate` của Command; bỏ qua kết quả tạo các task khác và init queue khóa | Thiếu task/queue có thể không được báo rõ; kiểm tra tất cả và báo lỗi xác định |
| Vừa | Stack overflow check và malloc-failed hook đang tắt; nhiều task chỉ có 130 word stack | Chưa có đo stack/heap thực tế; bật chẩn đoán và đo high-water mark trước khi kết luận stack đủ |
| Vừa | I²C mềm và chờ EEPROM dùng vòng bận / `HAL_Delay()` | Tăng thời gian chiếm CPU và thời gian mỗi vòng; đo timing trên board, dùng chờ RTOS ở vị trí phù hợp |
| Vừa | Mật khẩu lưu dạng chữ số trực tiếp và CRC; không có giới hạn số lần thử | CRC phát hiện lỗi dữ liệu, không bảo mật mật khẩu; cần chính sách truy cập nếu dùng ngoài môi trường bài tập |

Đây là rủi ro suy ra từ đường truy cập và cách chia task, không phải kết quả tái hiện lỗi trên thiết bị. Xem [data flow và FSM](program.md) để đối chiếu vị trí trao đổi dữ liệu.

## 8. Mã nguồn đối chiếu

| Nội dung | File / hàm chính |
| --- | --- |
| UI và thời điểm mở/ghi log | `Dev/M0_APP/app_control/app_control.c`: `State_Checking()`, `State_ShowUser()` |
| Database, mật khẩu, seed user | `Dev/M0_APP/app_system/app_system.c`: `App_System_InitDB()`, `App_System_AddCard()`, `App_System_ChangePassword()` |
| Protocol serial | `Dev/M0_APP/app_command/app_command.c`: `execute_command()`, `send_response()` |
| RTC / timestamp | `Dev/M0_APP/app_clock/app_clock.c`: `App_Clock_Get()`, `App_Clock_Init()` |
| Queue khóa | `Dev/M0_APP/app_doorlock/app_doorlock.c`: `App_DoorLock_Open()` |
| Driver giao tiếp | `Dev/M3_DRIVER/COMPONENT/driver_uart/driver_uart.c`, `Dev/M3_DRIVER/DEVICES/driver_mcp/driver_mcp_i2c_gpio.c` |
