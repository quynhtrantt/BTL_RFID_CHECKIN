# Access Control Monitor — v1

Website tiếng Việt giám sát một cửa bằng HTML/JavaScript và Firebase Realtime Database.

## Mở website

```powershell
cd "D:\file bai hoc\LAP TRINH HE THONG NHUNG\WEB_code"
node scripts/serve.js
```

Mở **http://127.0.0.1:8080**. Website tự kết nối Firebase thật, **không yêu cầu đăng nhập**. Project `test-a2bf5` đã được điền theo cấu hình người dùng cung cấp. Nhấn Ctrl+F5 nếu đang mở bản cũ.

Chỉ mở `http://127.0.0.1:8080/?demo=1` hoặc chọn “Về mô phỏng” khi muốn xem dữ liệu mẫu. Chọn “Dữ liệu Firebase” để quay lại dữ liệu thật. Mất mạng không tự chuyển thành demo.

## Đọc và upload công khai

`database.rules.json` cho phép mọi người đọc/ghi trong nhánh `accessControl`, kèm index lịch sử. Người biết URL có thể sửa/xóa dữ liệu trong nhánh này; chỉ sử dụng dữ liệu thử, không lưu mật khẩu hoặc thông tin cá nhân.

Trong Firebase Console → Realtime Database → Rules, gộp nhánh này vào rules hiện có và Publish; giữ dữ liệu và rules các nhánh nhiệt độ nếu cùng project. File local không tự thay rules trên server.

```json
{
  "rules": {
    ".read": false,
    ".write": false,
    "accessControl": {
      ".read": true,
      ".write": true,
      "events": {
        "door-01": { ".indexOn": ["timestamp"] }
      }
    }
  }
}
```

Không cần Authentication, roles, tài khoản ESP hoặc token trong chế độ này. ESP có thể gửi REST trực tiếp, không thêm `?auth=`. Website chỉ đọc; chức năng quản trị/điều khiển cửa chưa được triển khai trong v1.

Bản rules xác thực cũ được giữ tại `database.rules.authenticated.json`. Muốn dùng lại đăng nhập sau này, đặt `publicReadAccess: false` và rà soát lại toàn bộ quyền/roles, không chỉ ẩn nút ở frontend.

## Dữ liệu website đọc

```text
accessControl/
  devices/door-01/{name,lastSeen,lockOutput,lockUpdatedAt}
  users/door-01/<UID HEX>/{name,enabled,updatedAt}
  events/door-01/<eventId>/{timestamp,type,uid,name,direction,openedAt?,reason?}
```

Timestamp là Unix milliseconds. `type` là `access_granted`, `access_denied` hoặc `button_open`. Heartbeat gửi mỗi 15 giây; offline sau 45 giây. Tham khảo `DEVICE_PROTOCOL.md` và `sample-data.json`. Các nhánh nhiệt độ không tự chuyển thành log RFID.

## Chức năng

- Dashboard, lịch sử hợp lệ/bị từ chối/mở bằng nút, biểu đồ theo giờ và danh sách thẻ.
- Lọc ngày UTC+7, tìm tên/UID/lý do, phân trang và xuất Excel `.xlsx` thực cho toàn bộ bộ lọc.
- Giao diện desktop/mobile, trạng thái tải/rỗng/lỗi và chuyển chế độ mô phỏng rõ ràng.
- PB15 là đầu ra khóa; chưa có cảm biến cửa. Lượt quẹt chưa xác định số người hiện diện hoặc chiều vào/ra.
- Tối đa 31 ngày/5000 sự kiện mỗi lần. Vượt giới hạn hoặc gặp dữ liệu sai định dạng thì báo và khóa export để tránh báo cáo thiếu/sai.

## Build và kiểm tra

Dùng Node.js 20+, không cần cài dependency:

```powershell
node --test tests/*.test.js
node scripts/build.js
```

Build tạo `dist/`; Firebase Hosting dùng `public/`. Kiểm tra Chrome cài sẵn: `node scripts/browser-check.js`. Script kiểm tra desktop/mobile, lọc, Excel và đồng bộ Firebase công khai; ảnh/file tải xuống nằm trong `test-artifacts/`, được Git bỏ qua. Browser test cần mạng cho Firebase thật.

Nếu muốn xuất bản, kiểm tra đúng project rồi chạy:

```powershell
firebase.cmd deploy --only hosting --project test-a2bf5
```

## Phần thiết bị còn cần tích hợp

Firmware STM32 đã có task heartbeat và gửi UID quẹt thẻ hợp lệ/bị từ chối qua ESP8266 AT trên USART2 PA2/PA3. Mỗi lượt quẹt upload cũng cập nhật heartbeat; có queue RAM 4 lượt, timeout/retry và log trên terminal USART1. Xem `SOFTWARE/1.SOURCE/Dev/M0_APP/app_network/README.md` để đấu dây và nạp bản mới. Chưa đồng bộ danh sách người dùng, sự kiện nút mở khóa hoặc lưu offline bền vững. Thêm thẻ, đổi pass và xóa thẻ trên web thuộc v2. Chưa tự xóa dữ liệu theo thời gian lưu.

Tham khảo: [Firebase realtime reads](https://firebase.google.com/docs/database/web/read-and-write), [Database Rules](https://firebase.google.com/docs/database/security/get-started), [REST và server timestamp](https://firebase.google.com/docs/database/rest/save-data).
