# Kiến trúc chương trình, data flow và máy trạng thái

Trang này phân biệt **task FreeRTOS**, **hàm chạy trong task**, và **FSM nghiệp vụ/driver**. Không phải mỗi module APP có một task riêng. Các biểu đồ Button, Keypad, System và Command là mô hình hóa hành vi từ biến/cờ; Control, DoorLock và driver RFID có enum trạng thái thực sự trong C.

## 1. Danh sách task đang tạo

Nguồn: `Dev/M0_APP/app_main.c`, hàm `App_Task()`. File `Dev/M1_Sys/app_rtos.c` hiện rỗng. Có 7 task ứng dụng, tất cả priority **1**; FreeRTOS còn có Idle task và timer service do `configUSE_TIMERS = 1` (priority 2).

| Task entry | Công việc | Chờ giữa các lượt | Stack yêu cầu |
| --- | --- | --- | --- |
| `App_Button_FreeRtos` | Debounce ba nút; nút khóa gửi queue trực tiếp | `pdMS_TO_TICKS(10)` | 130 word / 520 byte |
| `App_Keypad_FreeRtos` | Scan keypad, debounce, công bố phím | 10 tick | 130 word / 520 byte |
| `App_RFID_FreeRtos` | Tiến một bước đọc UID, lọc lặp | 10 tick | 260 word / 1040 byte |
| `App_Control_FreeRtos` | FSM giao diện/nghiệp vụ; gọi LCD và database | 10 tick | 130 word / 520 byte |
| `App_System_FreeRtos` | Theo dõi hoạt động keypad cho admin timeout | 10 tick | 130 word / 520 byte |
| `App_Command_FreeRtos` | Service UART, parser dòng, trả lời terminal | 10 tick | 512 word / 2048 byte |
| `App_DoorLock_FreeRtosTask` | Chờ queue hoặc deadline để bật/tắt PB15 | Block trên queue | 130 word / 520 byte |

Các kích thước byte ở trên áp dụng cho `StackType_t` 32-bit của port Cortex-M3. Tổng stack yêu cầu của 7 task là 6088 byte, chưa tính TCB, queue, Idle task, timer task và phần cấp phát khác trong heap 10 KiB. Không thể suy ra dung lượng stack còn trống nếu chưa đo thực tế.

Với tick 1 kHz hiện tại, 10 tick tương ứng 10 ms. `vTaskDelay(10)` là nghỉ sau khi hàm xong, nên chu kỳ thực tế gồm thời gian xử lý, thời gian chờ và trễ lập lịch. Không dùng các chu kỳ 100 ms RFID / 1 ms Command trong bảng `g_pTaskTable` cũ để mô tả các task này: `scheduler_init()` đang comment và đường chạy hiện tại gọi `vTaskStartScheduler()`.

LCD, RTC và database không có task chuyên biệt. LCD chạy chủ yếu trong Control; RTC được gọi bởi Control/Command và lúc khởi tạo; database được sửa từ Control, đọc từ Command. Task “System” không phải task thực hiện tất cả lời gọi `App_System_*`.

## 2. Luồng dữ liệu giữa các task

```mermaid
flowchart TD
    R[Task RFID / driver FSM] -->|card + new_card: biến dùng chung| C[Task Control / AppState_t]
    B[Task Button] -->|event BT1 / BT2: cờ| C
    K[Task Keypad] -->|event: một ký tự| C
    K -->|activity_count| S[Task System]
    S -->|activity_started trong session| C
    C -->|gọi đồng bộ| DB[App_System: session và image 128 byte]
    DB <-->|BSP MCP / đọc ghi| EE[EEPROM 0x57]
    C -->|kiểm tra điểm danh qua App_System| RTC[App_Clock / RTC 0x6F]
    C -->|UI_ShowMessage / UI_UpdateLine| LCD[App_LCD / PCF8574]
    C -->|App_DoorLock_Open| Q[Queue 1 phần tử: TickType_t]
    B -->|nút PB14| Q
    Q --> D[Task DoorLock]
    D --> OUT[PB15]
    IRQ[USART1 IRQ / HAL callbacks] <-->|RX FIFO / TX FIFO| U[Task Command]
    U -->|USERS / LOGS snapshot| DB
    U -->|TIME| RTC
```

Mũi tên biến/cờ **không phải** queue FreeRTOS. Queue khóa là kênh trao đổi RTOS rõ ràng trong luồng trên; phần còn lại phần lớn là lời gọi trực tiếp và bộ nhớ tĩnh dùng chung.

| Dữ liệu | Bên ghi / bên đọc | Đặc tính hiện tại |
| --- | --- | --- |
| `card`, `new_card`, `present`, `enabled` | RFID và Control thông qua API | Một slot sự kiện; thao tác lấy cờ và lấy UID không phải một giao dịch đồng bộ |
| `event`, `activity_count` keypad | Keypad → Control/System | Một ký tự, có thể bị phím sau ghi đè trước khi đọc |
| `button1.event`, `button2.event` | Button → Control | Task Button reset cờ mỗi lượt; getter cũng xóa cờ |
| `session` | Control và System | Chứa thẻ, user, timestamp, trạng thái admin và thông báo |
| `image[128]`, `password_bank`, `ready` | API System do Control/Command gọi | RAM cache của EEPROM; chưa có mutex bảo vệ snapshot |
| `door_queue` | Control/Button → DoorLock | Queue dài 1, `xQueueOverwrite()` giữ yêu cầu mới nhất |
| RX/TX FIFO | ISR và Command | FIFO có critical section bằng PRIMASK cho thao tác từng byte |

## 3. Data flow một lượt điểm danh

```mermaid
sequenceDiagram
    participant Card as Thẻ / RC522
    participant R as Task RFID
    participant C as Task Control
    participant Sys as App_System (chạy trong Control)
    participant RTC as RTC MCP79410
    participant D as Task DoorLock
    participant EE as EEPROM
    participant LCD as LCD
    Card->>R: UID qua driver nhiều bước
    R->>R: card = uid; new_card = true
    C->>R: HasNewCard / GetCard
    C->>Sys: PrepareAttendance (chụp UID, Stop công bố)
    C->>LCD: Đang kiểm tra
    Note over C: Chờ FSM tối thiểu 300 ms
    C->>Sys: CheckAttendance
    Sys->>Sys: FindCard / GetUser từ image
    Sys->>RTC: App_Clock_Get
    RTC-->>Sys: scan_time
    Sys-->>C: USER_FOUND
    C->>D: QueueOverwrite thời điểm yêu cầu
    D->>D: Bật PB15, chờ deadline 5 giây
    C->>LCD: Tên và UID
    Note over C: SHOW_USER tối thiểu 5 giây
    C->>Sys: CommitAttendance
    Sys->>EE: Ghi log / đọc verify / marker cuối
    EE-->>Sys: Thành công hoặc lỗi
    C->>LCD: Kết quả lưu
    Note over C: Thành công hiển thị thêm 5 giây
    C->>R: Start(false) khi trở lại IDLE
```

Hai bộ đếm 5 giây của Control và DoorLock chạy độc lập. DoorLock tính từ timestamp trong queue, còn Control tính từ `enter(STATE_SHOW_USER)`. Thời điểm vật lý có thể lệch do lập lịch, thao tác LCD và ghi EEPROM. Nếu không tìm được user hoặc không đọc được RTC, nhánh này chuyển sang kết quả lỗi và không gửi yêu cầu mở khóa.

## 4. FSM Task Control

Nguồn: `Dev/M0_APP/app_control/app_control.c`, enum `AppState_t`. Đây là FSM chính điều phối giao diện và nghiệp vụ.

```mermaid
stateDiagram-v2
    [*] --> IDLE: idle và ngoại vi sẵn sàng
    IDLE --> CHECKING: thẻ mới / PrepareAttendance thành công
    IDLE --> RESULT: UID không hỗ trợ
    CHECKING --> SHOW_USER: sau 300 ms / USER_FOUND / gửi mở khóa
    CHECKING --> RESULT: không có user hoặc RTC lỗi
    SHOW_USER --> RESULT: sau 5 giây / CommitAttendance
    RESULT --> IDLE: hết result_ms / idle
    IDLE --> MENU: phím * / Stop RFID
    MENU --> AUTH: BT1 đăng ký hoặc BT2 xóa hoặc # đổi pass
    AUTH --> RESULT: xác thực thất bại
    AUTH --> REGISTER_SCAN: đúng pass / ACTION_REGISTER
    AUTH --> DELETE_SELECT: đúng pass / ACTION_DELETE / có user
    AUTH --> NEW_PASSWORD: đúng pass / ACTION_PASSWORD
    AUTH --> RESULT: chọn xóa nhưng không có user
    REGISTER_SCAN --> REGISTER_CONFIRM: thẻ mới hợp lệ và chưa đăng ký
    REGISTER_SCAN --> RESULT: thẻ trùng hoặc UID không hỗ trợ
    REGISTER_CONFIRM --> RESULT: BT1 / ConfirmRegistration
    DELETE_SELECT --> DELETE_SELECT: BT2 / SelectNext
    DELETE_SELECT --> DELETE_AUTH: phím *
    DELETE_SELECT --> RESULT: không chọn được user
    DELETE_AUTH --> RESULT: nhập xong hoặc không hợp lệ / DeleteSelected
    NEW_PASSWORD --> RESULT: nhập xong hoặc không hợp lệ / SavePassword
```

Sơ đồ trên rút gọn phần lỗi và timeout để dễ đọc. Các luật chung được kiểm tra bởi `state_ready()` trước khi dispatch:

| Điều kiện | Hành động |
| --- | --- |
| RFID không ready, trừ khi đã ở `STATE_RFID_ERROR` | Gọi `idle()`, hiển thị lỗi RC522, vào `STATE_RFID_ERROR` |
| Storage không ready, trừ khi đang ở `STATE_STORAGE_ERROR` | Gọi `idle()`; nếu RFID tốt thì vào `STATE_STORAGE_ERROR` |
| Admin quá hạn | Gọi `idle()`; quay về chờ nếu ngoại vi tốt |
| `STATE_RFID_ERROR` + `#` | `App_RFID_Init()` rồi `idle()` |
| `STATE_STORAGE_ERROR` + `#` | `App_System_Init()`; nếu thành công thì `App_Clock_Init()`; sau đó `idle()` |

`idle()` ưu tiên báo lỗi RFID trước lỗi lưu trữ. `state_ready()` cho qua ngay nếu đang ở `STATE_RFID_ERROR`, để người dùng có thể thử lại. Không có trạng thái riêng cho lỗi RTC: lỗi này đi qua `STATE_RESULT`.

Mỗi `enter()` cập nhật timer, xóa event keypad và gọi `App_System_SetAdminMode(next >= STATE_MENU)`. Vì vậy các trạng thái menu/auth/register/delete/password là admin; trạng thái kết quả không giữ chế độ admin.

## 5. FSM Task DoorLock

Nguồn: `app_doorlock.c`, enum `DoorState_t`. `App_DoorLock_Init()` tạo queue một phần tử kiểu `TickType_t`, lưu callback và tắt PB15.

```mermaid
stateDiagram-v2
    [*] --> DOOR_CLOSED: khởi tạo
    DOOR_CLOSED --> DOOR_OPEN: nhận timestamp còn hạn / bật PB15
    DOOR_CLOSED --> DOOR_CLOSED: nhận yêu cầu đã quá 5 giây / tắt PB15
    DOOR_OPEN --> DOOR_OPEN: nhận timestamp mới còn hạn / đặt lại open_time
    DOOR_OPEN --> DOOR_CLOSED: timeout hoặc timestamp đã hết hạn / tắt PB15
```

Khi đóng, task block `portMAX_DELAY`. Khi mở, task chỉ chờ phần thời gian còn lại của 5 giây. Yêu cầu mới thay timestamp, kéo dài thời gian đến 5 giây tính từ yêu cầu mới nhất. Queue ghi đè nên nhiều yêu cầu chưa xử lý được gộp thành yêu cầu mới nhất; không xếp hàng mở từng lượt. Nút mở khóa và xác thực thẻ đều dùng cùng queue này.

## 6. Task RFID: FSM driver và lọc hiện diện

### FSM driver RC522

Nguồn: `driver_rfid.c`, enum `ReadStep_t`. Mỗi lượt task gọi `Driver_RFID_ReadUID()` thông qua BSP; driver thường trả `WAITING` thay vì hoàn thành toàn bộ giao thức trong một lần.

```mermaid
stateDiagram-v2
    [*] --> READ_IDLE
    READ_IDLE --> READ_REQUEST: cách last_read ít nhất 80 ms / gửi request
    READ_REQUEST --> READ_REQUEST: WAITING
    READ_REQUEST --> READ_IDLE: NO_CARD
    READ_REQUEST --> READ_UID: request OK / gửi anticollision
    READ_UID --> READ_UID: WAITING
    READ_UID --> READ_SELECT: nhận block / gửi select
    READ_SELECT --> READ_SELECT: WAITING
    READ_SELECT --> READ_UID: còn cascade level / tăng level
    READ_SELECT --> READ_HALT: UID hoàn tất / gửi halt / trả OK và UID
    READ_HALT --> READ_HALT: WAITING
    READ_HALT --> READ_IDLE: halt hoàn tất
```

Các nhánh lỗi gửi/nhận quay về `READ_IDLE` và trả `DRIVER_RFID_ERROR`; chúng không được vẽ thành một trạng thái ERROR riêng vì enum không có trạng thái đó. UID được công bố trước khi bước halt hoàn tất. Điều kiện “ít nhất 80 ms” không có nghĩa luôn trả một UID mỗi 80 ms.

### Bộ lọc ở `app_rfid.c`

```mermaid
stateDiagram-v2
    [*] --> ABSENT
    ABSENT --> PRESENT: đọc UID thành công / công bố nếu enabled
    PRESENT --> PRESENT: UID như cũ / không công bố lại
    PRESENT --> PRESENT: UID khác / công bố nếu enabled
    PRESENT --> ABSENT: 3 lần trả NO_CARD
    PRESENT --> ABSENT: driver không ready
```

`ABSENT/PRESENT` là cách mô hình hóa biến `present`, không phải enum trong source. `Start(true)` xóa `present` để nhận lại thẻ; `Stop()` chỉ đặt `enabled = false` và xóa `new_card`. `WAITING` không tăng bộ đếm misses. Với slot UID đơn, sự kiện có thể bị ghi đè nếu phía control chưa tiêu thụ kịp.

## 7. Task Button: debounce và phát hiện cạnh

Nguồn: `app_button.c`. Cả ba nút dùng cùng mô hình `raw`, `stable`, `changed`, `event`; mức nhấn được BSP quy đổi từ GPIO pull-up.

```mermaid
stateDiagram-v2
    [*] --> RELEASED
    RELEASED --> FILTER_PRESS: raw chuyển sang nhấn / lưu changed
    FILTER_PRESS --> RELEASED: raw trở lại nhả trước 50 ms
    FILTER_PRESS --> PRESSED: raw ổn định ít nhất 50 ms / event = true
    PRESSED --> FILTER_RELEASE: raw chuyển sang nhả / lưu changed
    FILTER_RELEASE --> PRESSED: raw trở lại nhấn trước 50 ms
    FILTER_RELEASE --> RELEASED: raw ổn định ít nhất 50 ms
```

Đây là mô hình debounce suy ra từ biến, không có enum tương ứng trong C. Mỗi lượt `App_Button_Task()` xóa cả ba event trước khi cập nhật. BT1/BT2 chờ Control đọc; event nút khóa được chính wrapper Button đọc ngay và gửi queue. Giữ nút không tự tạo lặp vì chỉ phát cạnh chuyển sang nhấn ổn định.

## 8. Task Keypad và máy nhập mật khẩu

Nguồn: `app_keypad.c`, `bsp_keypad.c`. Task quét ma trận, debounce **30 ms**, chỉ công bố khi phím ổn định đổi sang giá trị khác 0. Nó tăng `activity_count` và ghi vào một slot `event`; việc xây chuỗi mật khẩu được Control thực hiện qua `App_Keypad_PasswordTask()`.

```mermaid
stateDiagram-v2
    [*] --> SCAN
    SCAN --> DEBOUNCE: key khác raw / lưu thời điểm
    DEBOUNCE --> DEBOUNCE: raw lại thay đổi / đặt lại thời điểm
    DEBOUNCE --> SCAN: ổn định 30 ms / cập nhật stable
```

Ở cạnh chuyển sang phím khác 0, cập nhật `event` và `activity_count`. Giữ nguyên phím không tạo thêm ký tự. Không có hàng đợi nhiều phím và không xử lý tổ hợp nhiều phím.

```mermaid
stateDiagram-v2
    [*] --> WAITING: BeginPassword với kích thước hợp lệ
    WAITING --> WAITING: số / nối nếu còn chỗ
    WAITING --> WAITING: thừa số / đặt password_overflow
    WAITING --> WAITING: phím * / xóa chuỗi và overflow
    WAITING --> COMPLETE: # và đủ đúng số ký tự, không overflow
    WAITING --> INVALID: # nhưng thiếu hoặc thừa
    COMPLETE --> WAITING: ClearPassword hoặc BeginPassword
    INVALID --> WAITING: ClearPassword hoặc BeginPassword
```

`COMPLETE/INVALID/WAITING` tương ứng `AppPasswordStatus_t`. `BeginPassword()` cũng đặt INVALID nếu kích thước bằng 0 hoặc vượt `KEYPAD_PASS_MAX`. Giá trị password chỉ được getter trả về khi COMPLETE; các trạng thái khác trả `NULL`.

## 9. Task System: theo dõi admin timeout

Nguồn: `app_system.c`, `App_System_Task()`, `App_System_SetAdminMode()`, `App_System_AdminExpired()`.

```mermaid
stateDiagram-v2
    [*] --> NORMAL
    NORMAL --> ADMIN_ACTIVE: Control enter trạng thái admin
    ADMIN_ACTIVE --> ADMIN_ACTIVE: activity_count đổi / cập nhật activity_started
    ADMIN_ACTIVE --> ADMIN_EXPIRED: không hoạt động keypad trong 5000 ms
    ADMIN_EXPIRED --> NORMAL: Control thấy AdminExpired / idle
    ADMIN_ACTIVE --> NORMAL: Control vào trạng thái thường
```

Đây là mô hình từ `session.admin_active` và timer, không phải task block chờ event. Task System chỉ cập nhật mốc hoạt động; Control mới quyết định thoát admin. `SetAdminMode()` luôn đặt lại timer, kể cả khi chuyển từ trạng thái admin này sang trạng thái admin khác. Task vẫn chạy mỗi 10 tick ở chế độ thường.

## 10. Task Command và UART IRQ

Nguồn: `app_command.c`, enum `Reply_t`; driver ở `driver_uart.c` và `fifo.c`.

```mermaid
stateDiagram-v2
    [*] --> RX_LINE
    RX_LINE --> RX_LINE: nhận ký tự / tối đa 64 byte mỗi lượt
    RX_LINE --> EXECUTE: CR hoặc LF
    EXECUTE --> RX_LINE: dòng rỗng
    EXECUTE --> REPLY: HELP / USERS / LOGS / TIME hoặc lỗi
    RX_LINE --> REPLY: RX lost data
    REPLY --> REPLY: thiếu TX space hoặc còn dòng phản hồi
    REPLY --> RX_LINE: đã enqueue dòng phản hồi cuối
```

`RX_LINE/EXECUTE/REPLY` là mô hình suy ra; C dùng `reply == REPLY_NONE` để xác định có đang nhận lệnh. Khi còn phản hồi, task gọi `send_response()` rồi return, không tiếp tục parse lệnh mới. `send_response()` chỉ enqueue khi TX còn ít nhất 128 byte và xuất tối đa một dòng mỗi lần gọi.

Luồng IRQ:

1. `USART1_IRQHandler()` gọi `HAL_UART_IRQHandler()`.
2. RX callback đưa một byte vào RX FIFO rồi arm lại `HAL_UART_Receive_IT()`.
3. Driver task gom tối đa 64 byte TX vào buffer riêng và gọi `HAL_UART_Transmit_IT()`.
4. TX callback xóa trạng thái busy; lượt service tiếp theo có thể phát chunk tiếp.
5. Tràn RX đặt cờ lỗi, bỏ phần dòng còn lại đến CR/LF; Command trả lỗi và yêu cầu gửi lại.

Đã enqueue phản hồi cuối không có nghĩa byte cuối đã truyền xong trên dây; TX FIFO và HAL interrupt còn tiếp tục xử lý. Các FIFO có bảo vệ từng thao tác, nhưng nếu sau này thêm nhiều task cùng gửi một dòng thì cần bảo vệ toàn thông điệp để tránh xen byte.

## 11. Data flow và cấu trúc lưu trữ

### Bản đồ EEPROM 128 byte

Nguồn: các macro offset trong `app_system.c`. Tên file BSP `bsp_eeprom24c04` dễ gây nhầm: đường gọi thực tế đi tới `driver_mcp79410`, địa chỉ `0x57`, và giới hạn 128 byte.

| Vùng | Byte inclusive | Kích thước | Nội dung |
| --- | --- | --- | --- |
| Password bank 0 | 0–7 | 8 | Sequence 1 byte + 6 chữ số + CRC8 |
| Password bank 1 | 8–15 | 8 | Cùng định dạng; chọn bank hợp lệ mới hơn |
| User 0–7 | 16–71 | 8 × 7 | UID field 5 byte + metadata + CRC8 |
| Log 0 | 72–99 | 28 | Tên 12 + UID 5 + timestamp 4 + sequence 4 + marker 1 + CRC16 2 |
| Log 1 | 100–127 | 28 | Cùng định dạng |

Metadata user có flag UID 4 byte `0x80`, flag deleted `0x40`, và chỉ số tên từ bảng cấu hình. Trường UID có 5 byte trong định dạng, nhưng thẻ thêm mới chỉ được chấp nhận nếu UID dài 4 byte. Timestamp là số giây từ **01/01/2000**, không phải Unix epoch; mã không lưu múi giờ.

### Luồng ghi

```mermaid
flowchart TD
    Req[Control gọi API ghi] --> Rec[Tạo record và CRC]
    Rec --> BSP[BSP_MCP_WriteEEPROM]
    BSP --> Driver[Driver chia theo biên page 8 byte]
    Driver --> Write[Ghi I2C mềm tới 0x57]
    Write --> Wait[HAL_Delay 6 ms rồi ACK polling]
    Wait --> Verify[Đọc lại / so sánh từng byte]
    Verify -->|thành công| Cache[write_record cập nhật image RAM]
    Verify -->|lỗi| Error[ready = false / storage_error]
```

Database được load vào `image[]` lúc init và kiểm tra lại theo block 16 byte để phát hiện đọc không ổn định. Lookup user/log chủ yếu đọc cache, không phải luôn đọc EEPROM trực tiếp.

Password ghi sang bank còn lại trước khi chuyển `password_bank`. Log xóa marker đích, ghi record với marker chưa hợp lệ, rồi ghi marker hợp lệ sau cùng; CRC16 được tính cho record với marker hợp lệ. Cách này giúp loại record ghi dở, nhưng chưa phải cam kết an toàn tuyệt đối khi mất nguồn ở mọi thời điểm. User record chỉ ghi kèm CRC8, không có hai bank.

Hai log được so sequence để xác định mới/cũ. Khi cả hai hợp lệ, ghi đè log cũ; `ReadLog(0)` trả log mới nhất. Snapshot trong log chứa tên tại lúc điểm danh, khác với user record chỉ lưu chỉ số tên.

## 12. Ranh giới đồng bộ cần chú ý

Các sơ đồ mô tả **hiện trạng**. Nếu cải tiến, hướng phù hợp là đưa UID/phím/nút thành queue sự kiện, để Control hoặc một service duy nhất sở hữu session/database, và khóa chung mọi giao dịch RTC/EEPROM trên PB10/PB11. Không chỉ khóa mỗi thao tác GPIO vì một transaction I²C phải giữ liền mạch từ START tới STOP.

Các điểm kiểm chứng thực tế nên gồm: nhấn BT1/BT2 khi Control bận LCD, gửi `TIME` trong lúc ghi log/đổi mật khẩu, nhấn nút mở khóa liên tiếp, giữ/rút/thay thẻ, ngắt nguồn trong lúc ghi và đo stack high-water mark. Xem thêm [ma trận tính năng và rủi ro](features.md).
