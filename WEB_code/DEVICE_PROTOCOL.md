# Hợp đồng dữ liệu STM32 → ESP8266 → Firebase

## Phạm vi

Firmware hiện gửi heartbeat và sự kiện UID hợp lệ/bị từ chối qua ESP8266 AT trên USART2 PA2/PA3, kèm log SEND OK/ERR, UID QUEUED và HTTP trên terminal USART1. Keypad R2/R3 chuyển sang PA11/PA12; hai bus I²C giữ nguyên. Sự kiện được multi-path PATCH cùng heartbeat tới `/accessControl.json`; queue RAM giữ 4 lượt đến khi HTTP 200. Chưa đồng bộ danh sách người dùng, sự kiện nút hoặc `openedAt` của từng lượt mở khóa. Xem hướng dẫn trong `SOFTWARE/1.SOURCE/Dev/M0_APP/app_network/README.md`.

Theo yêu cầu mới, web dùng project `test-a2bf5` và đọc công khai, không đăng nhập. Nhánh `accessControl` cho phép upload không cần token khi rules đã được Publish. Chỉ dùng dữ liệu thử trong chế độ công khai.

## Cây dữ liệu

```text
accessControl/
  devices/door-01/{name,lastSeen,lockOutput,lockUpdatedAt}
  users/door-01/<UID HEX>/{name,enabled,updatedAt}
  events/door-01/<eventId>/{timestamp,type,uid,name,direction,openedAt?,reason?}
```

Xem `sample-data.json` để có ví dụ hoàn chỉnh. Không nhập file ví dụ lên database thật như thể đó là dữ liệu thiết bị. Mặc định website không tải file này; chế độ demo tự sinh mẫu theo ngày hiện tại.

| Trường | Quy ước |
| --- | --- |
| `timestamp` | Unix milliseconds, số nguyên, thời điểm ghi nhận quẹt/nhấn nút |
| `type` | `access_granted`, `access_denied`, `button_open` |
| `uid` | Chuỗi HEX viết hoa không dấu phân cách; thẻ hợp lệ 8 ký tự; thẻ bị từ chối 8–20 ký tự chẵn; mở bằng nút có thể bỏ trống |
| `name` | Snapshot tên khi xảy ra sự kiện, tối đa 80 ký tự; không tự đổi lịch sử khi đổi tên |
| `direction` | `unknown` mặc định; chỉ dùng `in`/`out` nếu có thông tin thật |
| `openedAt` | Tùy chọn; Unix ms khi đầu ra khóa thật sự được bật; không có trên lượt bị từ chối; từ timestamp tới tối đa 60 giây sau đó |
| `reason` | Mô tả ngắn khi bị từ chối hoặc lỗi; tối đa 160 ký tự |
| `lastSeen` | Thời điểm server nhận heartbeat thiết bị; dùng Firebase server timestamp `{ ".sv": "timestamp" }` |
| `lockOutput` | `on`, `off`, `unknown`; không dùng nhãn cửa vật lý mở/đóng |
| `lockUpdatedAt` | Unix ms khi báo trạng thái đầu ra; cập nhật cùng trạng thái khi gửi heartbeat mới |

RTC firmware đang dùng giây từ 01/01/2000. Công thức `unixMs = (rtcSeconds + 946684800) * 1000` **chỉ đúng nếu RTC lưu UTC**. Nếu RTC lưu giờ Việt Nam, cần trừ thêm `7 * 3600000`. Hiện firmware khởi tạo RTC theo giờ build, chưa có quy ước múi giờ được chốt; phải chọn quy ước trước khi gửi. Dùng `uint64_t` khi nhân 1000 để tránh tràn 32 bit. Website chỉ nhận Unix ms, không tự đoán đơn vị.

## Sự kiện phải phát từ firmware

| Điểm tích hợp | Nội dung cần gửi |
| --- | --- |
| `App_System_CheckAttendance()` | UID hợp lệ hoặc bị từ chối, tên nếu có, timestamp và lý do; trường hợp RTC lỗi cần thời gian đáng tin cậy từ gateway/server hoặc cơ chế đánh dấu riêng trước khi xuất báo cáo |
| Đầu ra chuyển sang bật trong DoorLock | Ghi thời điểm bật và liên kết thẻ nguồn; queue hiện chỉ có `TickType_t`, cần mở rộng message gồm event ID/UID/nguồn để tương quan chính xác |
| Nút PB14 | Tạo `button_open`, không bắt buộc UID; vẫn ghi lịch sử theo câu trả lời mục 8 |
| Khởi động và đổi đầu ra | Cập nhật trạng thái thiết bị, gửi heartbeat khoảng 15 giây/lần |
| Khởi tạo / thay đổi database | Đồng bộ danh sách thẻ và tên; không gửi mật khẩu keypad lên cloud |

Log EEPROM hiện chỉ lưu 2 lượt thành công và không đủ tái dựng tất cả thẻ bị từ chối hay thao tác nút. Không chỉ poll `LOGS` rồi giả định đã có lịch sử đầy đủ. Cần hàng đợi upload riêng và chiến lược lưu khi offline; giữ nguyên nhiệm vụ xử lý cửa không bị chặn bởi mạng.

## Upload công khai và retry

1. Dùng task mạng sở hữu UART dành cho ESP8266. Không trộn giao thức AT và terminal `USERS/LOGS/TIME` trên cùng đường truyền nếu chưa có phân chia rõ ràng.
2. Kết nối AP và TLS theo tài liệu AT đúng phiên bản. Dùng host `test-a2bf5-default-rtdb.asia-southeast1.firebasedatabase.app`, cổng 443. Đường HTTP: `PUT /accessControl/events/door-01/<eventId>.json` với JSON body; không cần `?auth=`. Heartbeat dùng `PUT /accessControl/devices/door-01.json`.
3. Tạo ID duy nhất trước khi upload, ví dụ `deviceId-bootId-sequence`, retry cùng ID và cùng payload để không nhân đôi lượt. Rules công khai cho phép cập nhật/xóa nên retry PUT sẽ ghi đè cùng record. Không dùng lại ID cho sự kiện khác; không thay timestamp gốc bằng server timestamp ở mỗi lần retry.
4. Lưu pending event cho đến khi có ACK thành công. Không đoán thành công chỉ từ `SEND OK`: đó là kết quả gửi payload AT, không phải HTTP 2xx từ Firebase. Parse response có status, body và độ dài.
5. Chế độ hiện tại không cần Authentication, custom claim hoặc tài khoản ESP. Nếu gặp HTTP 401/403, kiểm tra đúng project và rules công khai đã Publish; không coi mã lỗi đó là upload thành công.
6. Có thể gửi record đầy đủ hoặc PATCH `openedAt` vào đúng event ID khi đầu ra thực sự bật. Không tự suy ra thời điểm mở từ kết quả kiểm tra thẻ. Reader sẽ hiện “Chưa ghi nhận” nếu chưa có `openedAt`.

AT cần kiểm tra `AT+GMR`, phản hồi `OK/ERROR`, timeout, reconnect, TLS và từng chunk gửi/nhận theo giới hạn module. Không giả định mọi lệnh HTTP-level đều có sẵn. Espressif dẫn bản v2.2.2.0 tới [tài liệu nhánh ESP8266 v2.2.0.0](https://github.com/espressif/esp-at/releases); tham khảo [TCP/IP AT](https://docs.espressif.com/projects/esp-at/en/release-v2.2.0.0_esp8266/AT_Command_Set/TCP-IP_AT_Commands.html) và [Firebase REST](https://firebase.google.com/docs/database/rest/save-data).

## Kịch bản nghiệm thu end-to-end sau tích hợp

- Quẹt thẻ hợp lệ: thấy UID, thời gian quẹt và thời điểm đầu ra được bật; không tính hai lượt do retry.
- Quẹt thẻ lạ: xuất hiện lượt bị từ chối, không có `openedAt`.
- Nhấn nút: có log mở bằng nút, không yêu cầu UID.
- Ngắt ESP8266: hết heartbeat thì offline sau 45 giây; trạng thái khóa trở thành chưa xác định.
- Kết nối lại: upload pending không trùng; giữ đúng timestamp gốc.
- Xem/xuất một ngày ở UTC+7: không lẫn sự kiện 00:00 của ngày kế tiếp.
- Mở web không cần đăng nhập; log đúng schema xuất hiện khi được ghi vào nhánh đã quy định. Quyền đọc/ghi đang công khai, chưa áp dụng vai trò admin/viewer.

## V2 theo yêu cầu

Quét thẻ ở thiết bị tạo phiên đăng ký có thời hạn; admin điền tên trên web, gửi lệnh có ID, thiết bị kiểm tra còn slot và trả ACK. Chỉ khi ACK thành công mới đánh dấu thẻ đã đăng ký. Đổi pass/xóa thẻ cũng cần quyền admin phía backend/rules và ACK; ẩn nút ở giao diện không đủ để phân quyền.
