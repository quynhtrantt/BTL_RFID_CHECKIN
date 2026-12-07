# Kiến trúc tổng quan

Firmware triển khai thiết bị kiểm tra thẻ RFID, mở đầu ra khóa trong một khoảng thời gian và lưu điểm danh cục bộ. Người dùng thao tác qua RC522, keypad 4×3, ba nút nhấn và LCD 16×2; máy tính đọc dữ liệu qua USART1.

!!! info "Phạm vi phân tích"
    Nội dung phản ánh mã nguồn trong `SOFTWARE/1.SOURCE` được đọc ngày 05/12/2026, gồm thay đổi chưa commit. Đây là phân tích tĩnh, chưa xác nhận trên board. Các đường dẫn dưới đây tính từ thư mục firmware này.

## 1. Sơ đồ hệ thống

```mermaid
flowchart LR
    Card[Thẻ RFID] --> RC522[RC522]
    RC522 <-->|SPI1| MCU[STM32F103C8T6 / FreeRTOS]
    Key[Keypad 4x3] -->|GPIO| MCU
    Buttons[BT1 / BT2 / nút mở khóa] -->|GPIO| MCU
    MCU -->|I2C mềm PB6/PB7| LCD[PCF8574 / LCD 16x2]
    MCU <-->|I2C mềm PB10/PB11| MCP[MCP79410: RTC và EEPROM]
    MCU -->|PB15| Lock[LED biểu diễn trạng thái khóa]
    PC[Terminal máy tính] <-->|USART1 115200 8N1| MCU
```

`BSP_LED_Lock_Set()` hiện chỉ ghi GPIO PB15. Chưa có phản hồi cảm biến cửa hoặc xác nhận cơ cấu chấp hành; “mở cửa” trong tài liệu là yêu cầu bật đầu ra này.

## 2. Phân lớp mã nguồn

| Thư mục | Vai trò và module tiêu biểu |
| --- | --- |
| `Core/` | Startup, `main.c`, clock, khởi tạo GPIO/SPI/UART/I²C, handler ngắt |
| `Dev/M0_APP/` | `app_main.c`: khởi tạo và tạo task; `app_control`: FSM giao diện; `app_system`: nghiệp vụ và database; RFID, keypad, nút, LCD, RTC, UART, khóa |
| `Dev/M1_Sys/` | `scheduler.c`: scheduler hợp tác cũ; `app_rtos.c` hiện rỗng, không chứa phần tạo task |
| `Dev/M2_BSP/` | Ánh xạ board trong `board.h`, adapter RFID/LCD/UART/RTC/EEPROM và GPIO |
| `Dev/M3_DRIVER/COMPONENT/` | Truy cập GPIO, SPI, I²C mềm, UART/FIFO |
| `Dev/M3_DRIVER/DEVICES/` | Giao thức RC522, PCF8574/LCD, MCP79410 và I²C GPIO riêng cho MCP |
| `Dev/M4_MiddleWare/` | FreeRTOS, FIFO, formatter `printf`, event framework |
| `Dev/M5_test/` | Có `test_pcf.c` nhưng file này hiện là cầu nối `app_main()` → `App_Task()` |
| `Drivers/` | STM32 HAL và CMSIS |

Hướng gọi thông thường là APP → BSP → DRIVER → HAL/GPIO. Phân lớp chưa tuyệt đối: `app_system` gọi trực tiếp BSP lưu trữ, còn task command gọi API database và RTC. `app_main.c` vẫn chứa bảng scheduler và event cũ, nhưng không phải đường chạy chính.

## 3. Luồng khởi động thực tế

```mermaid
flowchart TD
    Reset[Reset_Handler / startup] --> Main[main / HAL_Init]
    Main --> Clock[SystemClock_Config]
    Clock --> Periph[MX_GPIO / UART1 / SPI1 / I2C1 / I2C2]
    Periph --> Bridge[app_main trong test_pcf.c]
    Bridge --> Task[App_Task trong app_main.c]
    Task --> Init[App_Init]
    Init --> Devices[Button / Keypad / LCD / RFID]
    Devices --> DB[App_System_Init: đọc và kiểm tra EEPROM]
    DB --> RTC[App_Clock_Init]
    RTC --> UI[App_ControlInit / App_Command_Init / App_DoorLock_Init]
    UI --> Create[Tạo 7 task ứng dụng]
    Create --> Run[vTaskStartScheduler]
```

`App_ControlInit()` chọn ngay màn hình chờ hoặc màn hình lỗi dựa trên trạng thái RFID/database. Giá trị trả về của một số hàm khởi tạo không được kiểm tra tại `App_Init()`; vì vậy không thể xem việc đi hết hàm này là tất cả ngoại vi đã hoạt động.

## 4. Cấu hình MCU và tài nguyên

| Hạng mục | Cấu hình đang có trong source |
| --- | --- |
| MCU / bộ nhớ | STM32F103C8T6; linker định nghĩa Flash 64 KiB, RAM 20 KiB |
| Clock | HSI, không PLL; SYSCLK/HCLK 8 MHz, APB1 4 MHz, APB2 8 MHz |
| FreeRTOS | Preemptive; tick 1 kHz; heap 10 KiB; stack tối thiểu 130 word |
| SPI1 | Master, mode 0, 8 bit, MSB first, prescaler 8; tương ứng khoảng 1 MHz với clock hiện tại |
| USART1 | 115200, 8N1; RX/TX bằng interrupt |
| I²C | Cube khởi tạo hai peripheral ở 100 kHz, nhưng luồng LCD/MCP hiện dùng bit-bang GPIO |
| Thời gian | `SysTick_Handler()` tăng HAL tick và gọi FreeRTOS tick sau khi scheduler chạy |

Không lấy tần số 72 MHz từ khả năng tối đa của chip để mô tả firmware này. Tương tự, không suy ra tốc độ I²C bit-bang bằng cấu hình `hi2c1/hi2c2`.

## 5. Kết nối board

| Thiết bị | Chân / địa chỉ |
| --- | --- |
| RC522 | SPI1 PA5 SCK, PA6 MISO, PA7 MOSI; CS PA4, RST PB0; IRQ PB1 |
| LCD/PCF8574 | PB6 SCL, PB7 SDA; địa chỉ 7-bit `0x27` |
| MCP79410 | PB10 SCL, PB11 SDA; RTC `0x6F`, EEPROM `0x57` |
| Keypad | Hàng PA0–PA3, cột PB3–PB5 |
| Nút | BT1 PB12; BT2 PB13; mở khóa PB14; đầu vào pull-up |
| Trạng thái khóa | PB15 |
| UART | PA9 TX, PA10 RX |

Driver RC522 có API IRQ, nhưng lệnh nối interrupt trong `BSP_RFID_Init()` đang comment; luồng hiện tại thăm dò trạng thái qua SPI. MSP tắt JTAG và giữ SWD để PB3/PB4 dùng cho keypad.

## 6. Điểm vào để đọc tiếp

| Câu hỏi | Mã nguồn cần đọc |
| --- | --- |
| Task nào thật sự chạy? | `Dev/M0_APP/app_main.c`: `App_Task()` |
| Người dùng đang ở màn hình nào? | `Dev/M0_APP/app_control/app_control.c`: `AppState_t`, `enter()`, `App_ControlTask()` |
| Thẻ được chấp nhận và lưu thế nào? | `Dev/M0_APP/app_system/app_system.c`: `App_System_CheckAttendance()`, `App_System_LogAttendance()` |
| Đầu ra khóa giữ trong bao lâu? | `Dev/M0_APP/app_doorlock/app_doorlock.c` |
| Dữ liệu serial đi qua ngắt thế nào? | `Core/Src/stm32f1xx_it.c`, `driver_uart.c`, `fifo.c` |

Xem [tính năng hiện tại](features.md) để biết các giới hạn nghiệp vụ, và [kiến trúc chương trình](program.md) để theo dõi task, luồng dữ liệu và FSM.
