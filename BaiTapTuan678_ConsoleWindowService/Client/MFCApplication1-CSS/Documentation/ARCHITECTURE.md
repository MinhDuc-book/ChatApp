# Kiến trúc hệ thống — MFCApplication1-CSS

Tài liệu này giải thích chi tiết kiến trúc phân lớp của ứng dụng **MFCApplication1-CSS**, trách nhiệm của từng công nghệ và luồng di chuyển của một tin nhắn theo cả hai chiều giữa người dùng và Windows Service `SvcEcho`.

---

## 1. Mô hình kiến trúc tổng thể

Thay vì vẽ giao diện bằng các control Win32/MFC truyền thống (`CListBox`, `CRichEditCtrl`, `CEdit`), `MFCApplication1-CSS` tách biệt rõ ràng **Lớp giao diện (Presentation Layer)** viết bằng HTML/CSS/JS và **Lớp mạng & nghiệp vụ (Native Layer)** viết bằng C++. Hai lớp giao tiếp qua **Microsoft Edge WebView2** bằng các thông điệp JSON có kiểm soát.

```mermaid
flowchart TB
    subgraph ClientApp["MFCApplication1-CSS.exe (Tiến trình Windows Native)"]
        subgraph WebLayer["WebView2 — Origin ảo https://appassets.local/"]
            HTML["index.html\n(Cấu trúc DOM & ngữ nghĩa)"]
            CSS["css/tokens.css, base.css,\nlayout.css, components.css\n(Bố cục & thẩm mỹ)"]
            JS["js/app.js, ui.js, state.js, bridge.js\n(Tương tác UI & trạng thái)"]
        end

        subgraph IntegrationLayer["Application/Integration/ (Cầu nối C++)"]
            WVHost["WebViewHost\n(Khởi tạo WebView2, Virtual Host,\nResize, Navigation Guard)"]
            Bridge["WebBridge\n(Validate JSON, Worker Queue,\nMarshal sang UI Thread)"]
            Json["JsonUtil\n(UTF-8/UTF-16, Escape/Parse JSON)"]
        end

        subgraph NativeLayer["Application/Native/ (MFC + Winsock2)"]
            MainDlg["CMainDlg / CChatCssApp\n(Cửa sổ MFC & vòng lặp thông điệp)"]
            Tcp["TcpChatClient\n(Winsock2 TCP, select/recv,\nFraming theo '\\n', Event đồng bộ)"]
        end
    end

    Server["Windows Service: SvcEcho\n(TCP Server 127.0.0.1:9999 + SQLite)"]

    HTML <--> CSS
    HTML <--> JS
    JS <-- "postMessage / message event (JSON)" --> WVHost
    WVHost <--> Bridge
    Bridge <--> Json
    MainDlg --> WVHost
    MainDlg -- "WM_APP_WEB_EVENT" --> WVHost
    Bridge -- "PostMessageW(WM_APP_WEB_EVENT)" --> MainDlg
    Bridge <--> Tcp
    Tcp <-- "TCP Stream (1|,2|,3|,4|,5|,6|,7|,NEW_MSG|,OK_SEND|)" --> Server
```

---

## 2. Trách nhiệm của từng thành phần

### 2.1 HTML (`Application/WebUI/index.html`)
- Định nghĩa **cấu trúc ngữ nghĩa (semantic structure)** của hai màn hình chính:
  - `#auth-view` (`<main>`): Khung đăng nhập / đăng ký (tương đương `CLoginDlg` và `CSigninDlg` ở bản MFC gốc).
  - `#chat-view` (`.app-shell`): Khung ứng dụng chat 2 cột gồm `<aside class="sidebar">` (người dùng hiện tại, trạng thái kết nối, ô tìm kiếm, danh sách bạn bè) và `<section class="chat-pane">` (header đối phương, banner thông báo/lỗi, lịch sử tin nhắn, thanh nhập tin nhắn).
- Cung cấp các thuộc tính hỗ trợ truy cập (**Accessibility / ARIA**) như `role="tablist"`, `role="listbox"`, `role="log"`, `aria-live="polite"`, `aria-label`.
- **Không** chứa logic mạng hay CSS inline phức tạp.

### 2.2 CSS (`Application/WebUI/css/`)
Được tách thành 4 tệp theo trách nhiệm để dễ học và bảo trì:
1. `tokens.css`: Khai báo toàn bộ **CSS Custom Properties** (`--color-*`, `--space-*`, `--font-*`, `--radius-*`, `--shadow-*`) bám sát `design-system/mfcapplication1-css/MASTER.md`.
2. `base.css`: Thiết lập `box-sizing: border-box`, reset margin/padding, kiểu chữ nền, vòng focus bàn phím `:focus-visible`, thanh cuộn và `@media (prefers-reduced-motion: reduce)`.
3. `layout.css`: Dựng khung màn hình bằng **CSS Grid** (`.auth-screen`, `.app-shell`) và **Flexbox** (`.sidebar`, `.chat-pane`, `.chat-messages`) để vùng tin nhắn tự cuộn độc lập trong khi header và ô nhập tin cố định.
4. `components.css`: Định kiểu chi tiết từng thành phần (thẻ auth, tab, nút bấm, status pill, avatar, chấm trạng thái online, bong bóng tin nhắn đến/đi, banner thông báo).

### 2.3 JavaScript (`Application/WebUI/js/`)
Được tách thành 4 module độc lập (không cần bundler hay Node.js):
1. `bridge.js`: Đóng gói giao tiếp với WebView2 (`window.chrome.webview.postMessage` và sự kiện `message`), cung cấp API rõ ràng (`login`, `register`, `connectToServer`, `disconnectFromServer`, `loadMessages`, `sendMessage`,...).
2. `state.js`: Lưu trạng thái phía giao diện (`view`, `connectionStatus`, `currentUser`, `friends`, `selectedFriend`, `messagesByFriend`, `notification`, `chatError`).
3. `ui.js`: Chỉ làm nhiệm vụ cập nhật DOM dựa trên `AppState`, sử dụng `textContent` cho mọi dữ liệu từ người dùng/server để chống XSS.
4. `app.js`: Lắng nghe sự kiện người dùng (click, submit form, tìm kiếm, nhấn Enter) và xử lý các sự kiện JSON đẩy từ C++ xuống.

### 2.4 WebView2 (`Application/Integration/WebViewHost.h/.cpp`)
- Nhúng nhân trình duyệt Microsoft Edge (Chromium) trực tiếp vào `HWND` của `CMainDlg`.
- Ánh xạ thư mục cục bộ `WebUI\` (tìm theo vị trí file `.exe` qua `GetModuleFileNameW`) vào tên miền ảo **`https://appassets.local/`** bằng `ICoreWebView2_3::SetVirtualHostNameToFolderMapping`.
- Chặn mọi điều hướng ra ngoài origin `https://appassets.local/` trong sự kiện `NavigationStarting`.
- Tự co giãn kích thước (`put_Bounds`) theo sự kiện `OnSize` của cửa sổ MFC.

### 2.5 Cầu nối C++ (`Application/Integration/WebBridge.h/.cpp` & `JsonUtil.h/.cpp`)
- Là lớp trung gian duy nhất giữa JavaScript và `TcpChatClient`.
- Nhận JSON từ `WebViewHost`, phân tích bằng `JsonUtil::ParseFlatObject`, kiểm tra tính hợp lệ (chặn rỗng, chặn ký tự phá giao thức `|`, `\r`, `\n`).
- Thực thi các thao tác mạng trên **1 luồng worker hàng đợi (`m_workerThread`)** để không bao giờ làm treo luồng giao diện (UI Thread).
- Khi nhận callback từ `TcpChatClient` (từ luồng mạng), tạo chuỗi JSON và gửi về `CMainDlg` bằng `::PostMessageW(m_hostHwnd, WM_APP_WEB_EVENT, ...)` để UI Thread gọi `ICoreWebView2::PostWebMessageAsJson` an toàn.

### 2.6 Lớp mạng C++ Native (`Application/Native/TcpChatClient.h/.cpp`)
- Tái sử dụng hoàn toàn giao thức và cơ chế Winsock2 TCP của `MFCApplication1`:
  - Kết nối tới `127.0.0.1:9999`.
  - Gửi gói tin kết thúc bằng `\n`, tách dữ liệu nhận được trong `ReceiverLoop()` theo `\n` (chống dính gói / cắt gói TCP).
  - Phân biệt gói tin phản hồi đồng bộ (`OK|...`, `FAIL|...` → đánh thức `m_responseEvent`) và gói tin đẩy bất đồng bộ từ server (`NEW_MSG|...`, `OK_SEND|...`, `7|ONLINE|...`, `7|OFFLINE|...` → gọi `ITcpChatObserver`).

---

## 3. Luồng gửi tin nhắn (UI → Windows Service)

```mermaid
sequenceDiagram
    actor User as Người dùng
    participant UI as HTML/JS (app.js + bridge.js)
    participant WV2 as WebView2 (WebViewHost)
    participant Bridge as WebBridge (Worker Thread)
    participant TCP as TcpChatClient (Winsock2)
    participant Svc as Windows Service (SvcEcho)

    User->>UI: Nhập tin nhắn & nhấn Enter / Gửi
    UI->>UI: Kiểm tra không rỗng, không chứa '|'
    UI->>WV2: postMessage({ action: "sendMessage", receiver, content })
    WV2->>Bridge: HandleWebMessage(jsonUtf8) [UI Thread]
    Bridge->>Bridge: EnqueueTask() -> Worker Thread
    Bridge->>TCP: SendChatMessage(receiver, content)
    TCP->>Svc: "3|sender|receiver|content\n" (TCP send)
    Svc->>Svc: Lưu vào SQLite (messages) & đẩy NEW_MSG cho receiver
    Svc-->>TCP: "OK_SEND|sender|receiver|content|sent_time\n"
    TCP->>Bridge: OnMessageSentAck(...) [Receiver Thread]
    Bridge->>WV2: PostMessageW(WM_APP_WEB_EVENT, json) -> UI Thread
    WV2-->>UI: PostWebMessageAsJson({ type: "messageSent", ... })
    UI->>User: Hiển thị bong bóng tin nhắn gửi (bên phải) & cuộn xuống đáy
```

---

## 4. Luồng nhận tin nhắn thời gian thực (Windows Service → UI)

```mermaid
sequenceDiagram
    participant Svc as Windows Service (SvcEcho)
    participant TCP as TcpChatClient (ReceiverLoop)
    participant Bridge as WebBridge
    participant MainDlg as CMainDlg (UI Thread)
    participant WV2 as WebViewHost
    participant UI as JS/HTML (app.js + ui.js)

    Svc-->>TCP: "NEW_MSG|alice|Xin chao|2026-12-05 17:20:00\n"
    TCP->>TCP: select() + recv() + tách từng dòng theo '\n'
    TCP->>Bridge: OnIncomingMessage("alice", "Xin chao", "2026-12-05 17:20:00")
    Bridge->>MainDlg: PostMessageW(WM_APP_WEB_EVENT, jsonPtr)
    MainDlg->>WV2: PostJsonMessage(*jsonPtr) [UI Thread]
    WV2-->>UI: Sự kiện 'message' { type: "messageReceived", sender: "alice", ... }
    alt Đang mở đúng cuộc trò chuyện với alice
        UI->>UI: AppUI.appendSingleMessage(msg) (bong bóng bên trái)
    else Đang mở người khác hoặc chưa chọn ai
        UI->>UI: Đẩy alice lên đầu danh sách + tăng badge chưa đọc + hiện banner thông báo
    end
```

---

## 5. Khả năng tương thích đồng thời với `MFCApplication1`

Trong `Server/WindowsService/ConsoleWindowService.cpp`:
- `ServiceWorkerThread` gọi `accept()` liên tục và tạo một `ClientThread` riêng cho mỗi socket kết nối tới.
- `ClientManager` lưu bảng ánh xạ `username -> SOCKET` được bảo vệ bằng `std::mutex`.
- Vì `MFCApplication1-CSS` sử dụng chính xác cùng định dạng gói tin (`1|`, `2|`, `3|`, `4|`, `5|`, `6|`, `7|ONLINE|`, `7|OFFLINE|`, `NEW_MSG|`, `OK_SEND|`) trên cổng `9999`, người dùng có thể đăng nhập tài khoản A trên `MFCApplication1.exe` và tài khoản B trên `MFCApplication1-CSS.exe` để nhắn tin qua lại trực tiếp mà không cần bất kỳ thay đổi nào ở Server.
