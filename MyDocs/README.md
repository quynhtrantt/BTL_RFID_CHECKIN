# Tài liệu phân tích STM32 RFID Check-in

Project MkDocs độc lập, gồm đúng ba trang tài liệu tiếng Việt. Phân tích dựa trên mã nguồn trong `SOFTWARE/1.SOURCE` tại thời điểm đọc ngày 05/12/2026, bao gồm thay đổi đang có trong working tree; không dùng binary trong `Debug/` để suy luận hành vi.

## Chạy từ thư mục này

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
.\.venv\Scripts\python.exe -m mkdocs serve
```

Mở <http://127.0.0.1:8000>. Nếu môi trường hiện tại đã cài các gói, có thể chạy ngay `python -m mkdocs serve`.

## Build và kiểm tra

```powershell
python -m mkdocs build --strict
```

Kết quả nằm trong `site/`, được bỏ qua bởi Git. Build này kiểm tra tài liệu, không biên dịch hay kiểm chứng firmware trên board. Các dependency được ghim theo phiên bản có sẵn trong môi trường tạo tài liệu.

Sơ đồ dùng Mermaid 11.4.1 từ jsDelivr; trình duyệt cần mạng để tải thư viện. Muốn xem hoàn toàn offline, lưu `mermaid.min.js` tương ứng vào `docs/assets/`, đổi URL trong `mkdocs.yml` thành `assets/mermaid.min.js`, rồi build lại. Không mở trực tiếp Markdown để kiểm tra sơ đồ; dùng site qua HTTP.

## Cập nhật

- `docs/index.md`: phần cứng, phân lớp và khởi động.
- `docs/features.md`: chức năng đã nối vào luồng chạy, giới hạn và điểm cần kiểm tra.
- `docs/program.md`: task, trao đổi dữ liệu, FSM và lưu trữ.

Các đường dẫn mã nguồn trong tài liệu tính từ `SOFTWARE/1.SOURCE/`. Tên hàm và trạng thái giữ nguyên để tra cứu bằng `rg`. Các sơ đồ trạng thái suy diễn từ biến/cờ được ghi rõ, phân biệt với enum FSM thực sự trong C.
