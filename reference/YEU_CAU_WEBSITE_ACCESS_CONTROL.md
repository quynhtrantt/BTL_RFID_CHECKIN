# Đề xuất website giám sát Access Control và 10 câu hỏi làm rõ

## Cơ sở đề xuất

Website tham khảo là `reference/temperature-web.zip`: HTML/CSS/JavaScript, Firebase Realtime Database và Firebase Hosting. Hiện trang có trạng thái kết nối Firebase, giá trị nhiệt độ, thống kê, biểu đồ theo ngày và bảng lịch sử. Có thể tái sử dụng cấu trúc này và thay nội dung bằng dữ liệu kiểm soát ra vào.

Firmware tại `SOFTWARE/1.SOURCE` đã có RFID, quản trị thẻ bằng keypad/nút nhấn, RTC, đầu ra khóa PB15 và UART với `USERS`, `LOGS`, `TIME`, `HELP`. Giới hạn hiện tại là 8 thẻ, 2 log; chỉ hỗ trợ UID 4 byte ở lớp nghiệp vụ. Mở đầu ra khóa và lưu log là hai bước khác nhau. Chưa thấy luồng đồng bộ Firebase hoặc nhận lệnh web trong phần firmware đã phân tích; file thử HTTP ngoài firmware không đủ xác nhận đường truyền đã hoạt động.

## Các tính năng đề xuất

### Bản đầu tiên: giám sát

| Tính năng | Nội dung nên có |
| --- | --- |
| Dashboard | Thiết bị đang chọn, kết nối thiết bị, lần nhận dữ liệu cuối, lượt truy cập hợp lệ và bị từ chối trong ngày |
| Dòng sự kiện trực tiếp | Thời gian, thiết bị/cửa, UID, tên nếu có, loại sự kiện, kết quả và lý do |
| Lịch sử truy cập | Lọc theo khoảng ngày, thẻ/người, cửa và kết quả; phân trang; xuất CSV nếu cần |
| Danh sách thẻ | Xem UID, tên, trạng thái đăng ký và thời điểm đồng bộ; phân biệt dữ liệu đã xác nhận với dữ liệu đang chờ |
| Trạng thái hệ thống | Mất kết nối, dữ liệu quá cũ, lỗi RTC/EEPROM/RC522 nếu thiết bị có gửi các thông tin này |
| Tài khoản | Đăng nhập; giới hạn người được xem dữ liệu cá nhân và lịch sử |
| Giao diện | Tiếng Việt, dùng được trên điện thoại; có trạng thái đang tải, chưa có dữ liệu, lỗi và dữ liệu quá cũ |

Khi chuyển từ trang nhiệt độ: ô giá trị chính thành trạng thái thiết bị/đầu ra khóa; min/max/trung bình thành thống kê truy cập; biểu đồ nhiệt độ thành số lượt theo giờ; bảng mẫu đo thành bảng sự kiện.

### Mở rộng sau khi chốt giao thức

- Quản trị thẻ và người dùng từ web: thêm, đổi tên, thu hồi; theo dõi xác nhận từ thiết bị.
- Điều khiển mở khóa từ xa: phân quyền, xác nhận thao tác, thời hạn lệnh, phản hồi thực thi và nhật ký người thao tác.
- Nhiều thiết bị/cửa, cảnh báo theo quy tắc và báo cáo điểm danh nếu đúng mục tiêu sử dụng.

Không thể hiện “cửa đang mở/đóng thực tế” nếu chỉ có mức đầu ra PB15 mà chưa có cảm biến cửa. Kết nối Firebase của trình duyệt cũng không chứng minh STM32 đang online; cần heartbeat hoặc thời điểm thiết bị gửi dữ liệu cuối. Các tính năng mở rộng có thể cần sửa firmware và thêm gateway/backend.

## 10 câu hỏi làm rõ yêu cầu

Điền vào dòng **Trả lời** của từng mục. Có thể chọn gợi ý hoặc mô tả phương án khác; “chưa quyết định” cũng là một câu trả lời hữu ích.

### 1. Mục tiêu chính và phạm vi bản đầu tiên của website là gì?

Gợi ý: **giám sát truy cập và lịch sử**; điểm danh người dùng; hoặc quản trị đầy đủ gồm điều khiển cửa. Hãy ghi các chức năng bắt buộc để bản đầu được xem là hoàn thành.

**Trả lời:** khi có thẻ hợp lệ thì hiện lên trong mục lượt đã quẹt và thời gian quẹt. đồng thời thẻ không hợp lệ cũng cần được lưu log lại. khi có thẻ hợp lệ thì cửa mở, lưu lại dữ liệu là cửa mở lúc mấy h, do thẻ nào( nếu do nút thì ko cần). và có thể nhập thêm thẻ hợp lệ, đổi pass, xoá thẻ, tên người dùng...

### 2. Những ai sẽ sử dụng website và mỗi nhóm được phép làm gì?

Gợi ý: một admin; admin và người chỉ xem; hoặc admin, bảo vệ và người xem điểm danh cá nhân. Cho biết có cần đăng nhập và cách cấp tài khoản mong muốn.

**Trả lời:** chỉ admin mới có quyền đổi pass, xoá thẻ và thêm thẻ 

### 3. Quy mô cần hỗ trợ lúc demo và khi mở rộng là bao nhiêu?

Gợi ý: một board/một cửa/tối đa 8 thẻ như firmware hiện tại; hoặc nhiều cửa và nhiều người. Nêu số board, cửa và người dự kiến để quyết định cách chọn thiết bị và tổ chức dữ liệu.

**Trả lời:** chỉ càn 1 cửa 

### 4. Đường truyền thực tế từ STM32 tới website sẽ đi qua thành phần nào?

Gợi ý: STM32 → ESP8266/ESP32 → Firebase; STM32 → USB/UART → chương trình trên máy tính → Firebase; hoặc phương án khác. Ghi rõ phần cứng/phần mềm đã có, phần đã chạy được và có cho phép sửa firmware hay không.

**Trả lời:** STM32 → ESP8266/ESP32 → Firebase, phần cứng sử dụng esp 8266 với tập lệnh at command firmware version ESP-WROOM-02-AT-V2.2.2.0

### 5. Nguồn dữ liệu mà website phải đọc hiện có cấu trúc như thế nào?

Nếu đã có Firebase, mô tả các nhánh dữ liệu và dán một JSON mẫu đã ẩn thông tin cá nhân cho thiết bị, người dùng và sự kiện. Nếu chưa có, xác nhận cần thiết kế mới. Làm rõ timestamp là Unix giây, Unix mili giây hay số giây từ năm 2000 như firmware hiện tại; không gửi mật khẩu, token hoặc khóa riêng.

**Trả lời:** bạn hãy đề xuất, tôi chỉ cần thông tin đơn giản về số lượng người vào ra, thời gian truy cập UID của thẻ 

### 6. Website chỉ xem dữ liệu hay còn phải gửi các thao tác nào xuống thiết bị?

Gợi ý: chỉ xem; mở khóa; thêm/xóa thẻ; đổi tên; đồng bộ thời gian; thay thời gian mở khóa. Với thao tác cần có, ghi ai được thực hiện và có cần thiết bị trả xác nhận thành công/thất bại. Firmware hiện chưa có lệnh UART thực hiện các thao tác quản trị này.

**Trả lời:** … hiện tại version 1 chỉ cần giám sát, nhưng sau đó tôi muốn chức năng thêm người dùng trên web bằng cách quẹt thẻ dưới thiết bị và nhập thông tin trên web 

### 7. Những trạng thái và cảnh báo nào phải hiển thị trực tiếp trên dashboard?

Gợi ý: online/offline, lần đồng bộ cuối, đầu ra khóa bật/tắt, cửa mở/đóng từ cảm biến, lỗi RC522/RTC/EEPROM, nhiều lượt quét bị từ chối. Ghi trạng thái nào phần cứng đã đo được, độ trễ chấp nhận và khoảng mất dữ liệu để coi thiết bị offline.

**Trả lời:** …trạng thái online/offline

### 8. Lịch sử cần lưu những loại sự kiện nào và giữ trong bao lâu?

Gợi ý: thẻ hợp lệ, thẻ bị từ chối, mở bằng nút, mở từ web, thay đổi thẻ, lỗi thiết bị. Chọn thời gian lưu như 7/30/90 ngày và nêu yêu cầu giữ/gửi bù sự kiện khi mất mạng. EEPROM hiện chỉ giữ 2 log nên không đủ để bảo đảm lịch sử dài hạn nếu không bổ sung cơ chế lưu và đồng bộ.

**Trả lời:** … thẻ hợp lệ, thẻ bị từ chối, mở bằng nút,


### 9. Bạn cần những bộ lọc, thống kê và báo cáo nào để sử dụng dữ liệu?

Gợi ý: tìm tên/UID, lọc theo ngày/cửa/kết quả, số lượt theo giờ, danh sách người đã quét và xuất CSV. Nếu dùng cho điểm danh, mô tả quy tắc đi muộn, vào/ra và quét lặp; một lượt quét hiện chưa tự xác định được chiều vào/ra hay thời gian có mặt.

**Trả lời:** … tôi muốn xuất 1 file excel filter theo ngày 

### 10. Bạn muốn giữ hoặc thay đổi giao diện mẫu và triển khai bản đầu theo hình thức nào?

Gợi ý: giữ phong cách hiện tại và đổi nội dung; hoặc dashboard có menu riêng cho Tổng quan, Lịch sử, Thẻ và Thiết bị. Ghi nhu cầu điện thoại/máy tính, màu/tên hiển thị, chạy local hay Firebase Hosting, cùng mốc demo nếu có. Nếu đường truyền chưa xong, cho biết có chấp nhận chế độ dữ liệu mô phỏng được gắn nhãn rõ hay không.

**Trả lời:** … bạn hãy đề xuất 1 giao diện thông dụng là đc 

## Bước tiếp theo sau khi trả lời

Từ các câu trả lời, chốt danh sách màn hình, chức năng ưu tiên, cấu trúc dữ liệu và giao thức thiết bị; sau đó sửa website tham khảo. File này là bản đề xuất và thu thập yêu cầu, chưa thay đổi firmware hoặc triển khai website.
