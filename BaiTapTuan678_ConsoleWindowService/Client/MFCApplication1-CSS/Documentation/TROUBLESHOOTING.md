# Khắc phục sự cố (Troubleshooting) — MFCApplication1-CSS

Tài liệu này tổng hợp các lỗi thực tế có thể gặp khi biên dịch, chạy WebView2 hoặc kết nối TCP với Windows Service `SvcEcho`, kèm nguyên nhân và cách xử lý cụ thể.

---

## 1. Lỗi khởi tạo WebView2 (`Khong the khoi tao WebView2 Environment`)

- **Triệu chứng:** Khi mở `MFCApplication1-CSS.exe`, xuất hiện hộp thoại lỗi báo không khởi tạo được WebView2 Environment hoặc cửa sổ trắng trơn.
- **Nguyên nhân có thể gặp:**
  1. Máy chưa cài **Microsoft Edge WebView2 Runtime**.
  2. Thiếu file `WebView2Loader.dll` nằm cùng thư mục với `MFCApplication1-CSS.exe`.
  3. Không gọi `AfxOleInit()` (COM STA) trước khi khởi tạo WebView2.
- **Cách khắc phục:**
  1. Kiểm tra thư mục `C:\Program Files (x86)\Microsoft\EdgeWebView\Application`. Nếu không có, cài đặt Evergreen WebView2 Runtime từ Microsoft.
  2. Rebuild lại dự án để `packages\Microsoft.Web.WebView2.1.0.4370.26\build\native\Microsoft.Web.WebView2.targets` tự copy `WebView2Loader.dll` sang `x64\Debug\` (hoặc `x64\Release\`).
  3. Kiểm tra `%LOCALAPPDATA%\MFCApplication1-CSS\WebView2` có quyền ghi hay không.

---

## 2. Thiếu thư mục giao diện (`Khong tim thay thu muc giao dien WebUI (index.html)`)

- **Triệu chứng:** Ứng dụng báo lỗi không tìm thấy `WebUI\index.html` ngay khi khởi động.
- **Nguyên nhân:** Copy riêng file `MFCApplication1-CSS.exe` sang nơi khác mà quên mang theo thư mục `WebUI\`, hoặc Post-Build Event chưa chạy.
- **Cách khắc phục:**
  - Khi chạy hoặc phân phối `MFCApplication1-CSS.exe`, luôn đặt thư mục `WebUI\` và `WebView2Loader.dll` **cùng cấp** với file `.exe`.
  - Trong Visual Studio, chạy **Rebuild Solution** để Post-Build Event (`xcopy "$(ProjectDir)Application\WebUI" "$(OutDir)WebUI\" /E /I /Y /Q`) đồng bộ đầy đủ 10 tệp frontend.

---

## 3. Giao diện hiện nhưng mất CSS, JS hoặc icon SVG không hiển thị

- **Triệu chứng:** Nội dung chữ hiện ra dạng thô không có màu sắc/bố cục, hoặc không có biểu tượng SVG.
- **Nguyên nhân:**
  1. Bạn sửa file trong `Application\WebUI\` nhưng chưa build lại nên bản trong `x64\Debug\WebUI\` vẫn là bản cũ hoặc thiếu file.
  2. Sai đường dẫn tương đối trong `index.html` (`css/tokens.css`, `assets/icons.svg#icon-...`).
  3. Bị chặn bởi `NavigationStarting` nếu cố nạp tài nguyên ngoài origin `https://appassets.local/`.
- **Cách khắc phục:**
  - Rebuild dự án (hoặc copy `Application\WebUI\` sang `x64\Debug\WebUI\`).
  - Ở bản **Debug**, nhấn `F12` ngay trong cửa sổ `MFCApplication1-CSS.exe` để mở **WebView2 DevTools**, kiểm tra tab **Network** và **Console** xem file nào trả về `404` hoặc lỗi cú pháp JS/CSS.

---

## 4. Cầu nối JS ↔ C++ không hoạt động (Bấm nút không có phản hồi)

- **Triệu chứng:** Nhấn **Đăng nhập** hoặc **Gửi** nhưng không có thông báo lỗi cũng không có phản hồi từ C++.
- **Nguyên nhân:**
  1. Mở trực tiếp `Application\WebUI\index.html` bằng trình duyệt Chrome/Edge bên ngoài thay vì chạy `MFCApplication1-CSS.exe` (khi đó `window.chrome.webview` là `undefined`).
  2. Tên `action` gửi từ `bridge.js` không khớp với nhánh kiểm tra trong `WebBridge::HandleWebMessage`.
  3. Gửi payload JSON lồng object phức tạp vượt quá bộ phân tích phẳng `JsonUtil::ParseFlatObject`.
- **Cách khắc phục:**
  - Luôn chạy ứng dụng qua `MFCApplication1-CSS.exe`.
  - Mở DevTools (`F12` trong bản Debug), xem tab **Console** có cảnh báo `[Bridge] WebView2 runtime not available` hay không.
  - Đảm bảo mọi payload từ `bridge.js` là JSON phẳng 1 cấp (`{ action, ... }`) và khớp đúng khóa trong `WebBridge.cpp`.

---

## 5. Lỗi kết nối TCP (`Khong the ket noi toi Windows Service SvcEcho (127.0.0.1:9999)`)

- **Triệu chứng:** Đăng nhập hoặc kết nối báo không kết nối được tới `127.0.0.1:9999`.
- **Nguyên nhân:**
  1. Windows Service `SvcEcho` đang ở trạng thái `STOPPED` hoặc chưa cập nhật đường dẫn `.exe` mới.
  2. File cơ sở dữ liệu `D:\AAMduwccc\project\C++\usr.sql` chưa tồn tại hoặc tài khoản `LocalSystem` không truy cập được thư mục `D:\AAMduwccc\project\C++\`.
  3. Cổng `9999` đang bị một tiến trình khác chiếm dụng.
- **Cách khắc phục (chạy CMD bằng quyền Administrator):**
  ```cmd
  sc query SvcEcho
  sc qc SvcEcho
  sc start SvcEcho
  netstat -ano | findstr :9999
  ```
  Đảm bảo `BINARY_PATH_NAME` trỏ đúng tới `Server\WindowsService\x64\Debug\ConsoleWindowService.exe` và cổng `9999` ở trạng thái `LISTENING`.

---

## 6. Tin nhắn không cập nhật khi nhận hoặc bị cắt nội dung

- **Triệu chứng 1:** Người kia gửi tin nhắn nhưng cửa sổ không hiện gì cho đến khi tải lại.
  - **Kiểm tra:** Xem trạng thái pill ở góc trái có phải **"Đã kết nối"** (màu xanh) không. Nếu đang **"Mất kết nối"**, nhấn **"Kết nối lại"**. Kiểm tra `CMainDlg` có đăng ký `ON_MESSAGE(WM_APP_WEB_EVENT, &CMainDlg::OnWebEvent)` hay không.
- **Triệu chứng 2:** Gửi tin nhắn có chứa ký tự `|` bị chặn.
  - **Nguyên nhân:** Giao thức của `SvcEcho` tách trường bằng ký tự `|` (`3|sender|receiver|content`). Cả `app.js` và `WebBridge.cpp` đều chủ động chặn ký tự `|` để tránh làm hỏng gói tin.

---

## 7. Lỗi đa luồng hoặc treo cửa sổ khi đóng ứng dụng

- **Triệu chứng:** Bấm dấu `X` đóng cửa sổ nhưng tiến trình `MFCApplication1-CSS.exe` vẫn còn chạy ngầm trong Task Manager.
- **Nguyên nhân:** `ReceiverLoop()` bị kẹt trong `recv()`/`select()` hoặc `m_workerThread` chưa nhận tín hiệu dừng.
- **Cơ chế đã xử lý trong mã nguồn:**
  - `TcpChatClient::ReceiverLoop()` dùng `select()` với timeout 1 giây và kiểm tra `m_stopping` mỗi vòng lặp; `Disconnect()` gọi `shutdown(sock, SD_BOTH)` + `closesocket(sock)` + `SetEvent(m_responseEvent)` để đánh thức ngay mọi lệnh chờ rồi mới `join()`.
  - `MainDlg::OnDestroy()` gọi theo đúng thứ tự: `m_bridge->Shutdown()` → `m_tcpClient.Shutdown()` → `m_webViewHost.Shutdown()`.

---

## 8. Lỗi biên dịch trong Visual Studio (MSBuild)

| Lỗi | Nguyên nhân | Cách sửa |
|---|---|---|
| `Missing Microsoft.Web.WebView2 NuGet package` | Thư mục `packages\Microsoft.Web.WebView2.1.0.4370.26\` bị xóa hoặc thiếu | Khôi phục gói NuGet `Microsoft.Web.WebView2` phiên bản `1.0.4370.26` vào thư mục `packages\` |
| `Cannot open include file: 'afxwin.h'` | Visual Studio chưa cài thành phần **C++ MFC** | Mở Visual Studio Installer → Modify → cài **C++ MFC for latest build tools** |
| `error MSB8020: The build tools for v145 cannot be found` | Mở bằng phiên bản Visual Studio cũ hơn VS 18 | Mở bằng Visual Studio 18 (toolset `v145`) hoặc retarget toolset theo máy hiện tại |
| `LNK2019: unresolved external symbol __imp_WSAStartup` | Thiếu `ws2_32.lib` | Đã khai báo cả `#pragma comment(lib, "ws2_32.lib")` trong `TcpChatClient.cpp` lẫn `<AdditionalDependencies>` trong `.vcxproj` |
