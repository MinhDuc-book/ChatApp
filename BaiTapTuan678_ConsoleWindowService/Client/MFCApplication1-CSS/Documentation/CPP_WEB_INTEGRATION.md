# Tích hợp C++ Native với WebView2 (HTML/CSS/JS)

Tài liệu này giải thích chi tiết cách **C++ / MFC** nhúng **Microsoft Edge WebView2**, nạp giao diện cục bộ một cách an toàn và trao đổi dữ liệu hai chiều bất đồng bộ giữa lớp mạng **Winsock2 TCP** và giao diện **JavaScript**.

---

## 1. Điều kiện tiên quyết để nhúng WebView2 vào MFC

1. **Khởi tạo COM STA (`Application/Native/ChatApp.cpp`):**
   WebView2 dựa trên COM Single-Threaded Apartment (STA). Trong `CChatCssApp::InitInstance()`, ứng dụng gọi `AfxOleInit()` trước khi tạo `CMainDlg`:
   ```cpp
   if (!AfxOleInit()) {
       AfxMessageBox(_T("Khong the khoi tao COM/OLE cho WebView2."));
       return FALSE;
   }
   ```
2. **Cấu hình SDK trong Visual Studio (`MFCApplication1-CSS.vcxproj`):**
   Import file `.targets` của gói NuGet `Microsoft.Web.WebView2.1.0.4370.26`:
   ```xml
   <Import Project="packages\Microsoft.Web.WebView2.1.0.4370.26\build\native\Microsoft.Web.WebView2.targets" />
   ```
   Tệp này tự động thêm đường dẫn header `WebView2.h`, liên kết thư viện `WebView2Loader.dll.lib` và sao chép `WebView2Loader.dll` vào thư mục đầu ra (`x64\Debug\` hoặc `x64\Release\`).
3. **Không cần cài thêm thư viện WIL:** Dự án dùng trực tiếp `Microsoft::WRL::ComPtr` và `Callback` từ `<wrl.h>` có sẵn trong Windows SDK `10.0`.

---

## 2. Khởi tạo WebView2 & Virtual Host Mapping (`WebViewHost.cpp`)

Trong `Application/Integration/WebViewHost.cpp`, quá trình khởi tạo diễn ra bất đồng bộ qua 2 bước callback:

1. **Tạo Environment** với thư mục dữ liệu người dùng riêng tại `%LOCALAPPDATA%\MFCApplication1-CSS\WebView2` (tránh lỗi quyền ghi nếu `.exe` nằm trong thư mục chỉ đọc):
   ```cpp
   CreateCoreWebView2EnvironmentWithOptions(
       nullptr,
       userDataDir.c_str(),
       nullptr,
       Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(...));
   ```
2. **Tạo Controller** gắn vào `HWND` của `CMainDlg` và lấy đối tượng `ICoreWebView2`.
3. **Xác định thư mục `WebUI\` theo đường dẫn file `.exe`** (dùng `GetModuleFileNameW` trong `ResolveWebUiDirectory()`, **không phụ thuộc working directory**) và ánh xạ sang tên miền ảo `https://appassets.local/`:
   ```cpp
   ComPtr<ICoreWebView2_3> webview3;
   if (SUCCEEDED(m_webview.As(&webview3)) && webview3) {
       webview3->SetVirtualHostNameToFolderMapping(
           L"appassets.local",
           webUiDir.c_str(),
           COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_ALLOW);
   }
   m_webview->Navigate(L"https://appassets.local/index.html");
   ```

**Tại sao dùng Virtual Host Mapping thay vì `file:///` hay mở HTTP Server nội bộ?**
- Không cần mở thêm cổng TCP cục bộ hay chạy Node.js/HTTP server phụ.
- Tránh hoàn toàn lỗi CORS của giao thức `file:///` khi nạp tài nguyên cục bộ (`assets/icons.svg`, CSS, JS).
- Cho phép áp dụng kiểm soát origin chặt chẽ.

---

## 3. Giao tiếp JavaScript → C++ (`WebMessageReceived`)

### Phía JavaScript (`Application/WebUI/js/bridge.js`)
JavaScript gửi một object JSON sang native thông qua API có sẵn của WebView2:
```js
function postToNative(payload) {
  if (!isWebViewAvailable()) return false;
  global.chrome.webview.postMessage(payload);
  return true;
}

// Ví dụ khi người dùng gửi tin nhắn:
sendMessage(receiver, content) {
  return postToNative({ action: 'sendMessage', receiver, content });
}
```

### Phía C++ (`Application/Integration/WebViewHost.cpp` → `WebBridge.cpp`)
`WebViewHost` đăng ký sự kiện `add_WebMessageReceived`, lấy chuỗi JSON bằng `get_WebMessageAsJson`, đổi từ UTF-16 sang UTF-8 bằng `JsonUtil::WideToUtf8` rồi chuyển cho `WebBridge::HandleWebMessage`:
```cpp
m_webview->add_WebMessageReceived(
    Callback<ICoreWebView2WebMessageReceivedEventHandler>(
        [this](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) -> HRESULT {
            LPWSTR msgRaw = nullptr;
            if (SUCCEEDED(args->get_WebMessageAsJson(&msgRaw)) && msgRaw != nullptr) {
                const std::wstring wideJson(msgRaw);
                CoTaskMemFree(msgRaw);
                if (m_onMessage) {
                    m_onMessage(JsonUtil::WideToUtf8(wideJson));
                }
            }
            return S_OK;
        }).Get(),
    &m_webMessageToken);
```

---

## 4. Giao tiếp C++ → JavaScript & Đồng bộ đa luồng (Thread Marshaling)

**Quy tắc quan trọng của WebView2:** Mọi lệnh gọi vào `ICoreWebView2` (như `PostWebMessageAsJson`) **chỉ được phép chạy trên UI Thread** (luồng đã tạo WebView2). Trong khi đó, `TcpChatClient::ReceiverLoop()` và hàng đợi `WebBridge::WorkerLoop()` chạy trên **background threads** để không làm đơ giao diện!

### Cách giải quyết trong dự án (`WebBridge.cpp` + `MainDlg.cpp`)
1. Khi có sự kiện từ luồng mạng (ví dụ `OnIncomingMessage`), `WebBridge` tạo chuỗi JSON (escape an toàn bằng `JsonUtil::Quote`) và gọi `PostJsonToUi`:
   ```cpp
   void WebBridge::PostJsonToUi(const std::string& jsonUtf8) {
       if (m_shutdown.load() || m_hostHwnd == nullptr || !::IsWindow(m_hostHwnd)) {
           return;
       }
       auto* payload = new std::wstring(JsonUtil::Utf8ToWide(jsonUtf8));
       if (!::PostMessageW(m_hostHwnd, WM_APP_WEB_EVENT, 0, reinterpret_cast<LPARAM>(payload))) {
           delete payload; // Tránh rò rỉ bộ nhớ nếu cửa sổ đang đóng
       }
   }
   ```
2. Trên **UI Thread**, `CMainDlg::OnWebEvent` nhận thông điệp `WM_APP_WEB_EVENT`, bọc con trỏ vào `std::unique_ptr` để tự động giải phóng và chuyển cho `WebViewHost`:
   ```cpp
   LRESULT CMainDlg::OnWebEvent(WPARAM, LPARAM lParam) {
       std::unique_ptr<std::wstring> jsonPayload(reinterpret_cast<std::wstring*>(lParam));
       if (jsonPayload && m_webViewHost.IsReady()) {
           m_webViewHost.PostJsonMessage(*jsonPayload);
       }
       return 0;
   }
   ```
3. `WebViewHost::PostJsonMessage` gọi `m_webview->PostWebMessageAsJson(...)`.
4. Phía JavaScript (`bridge.js`), listener `window.chrome.webview.addEventListener('message', ...)` nhận trực tiếp object JSON đã được WebView2 giải mã và chuyển cho `handleNativeEvent` trong `app.js`.

---

## 5. Xử lý bất đồng bộ & Hàng đợi tác vụ (Worker Queue)

Trong `WebBridge`, mọi thao tác có thể chờ mạng (`login`, `register`, `connect`, `getFriends`, `loadMessages`, `sendMessage`) đều được đẩy vào `std::queue<std::function<void()>>` và chạy tuần tự trên `m_workerThread`:
- **Lợi ích 1:** Giao diện HTML/CSS vẫn phản hồi mượt mà ngay cả khi `SvcEcho` đang tắt hoặc mạng mất 5 giây timeout.
- **Lợi ích 2:** Đảm bảo thứ tự thao tác nhất quán (`login` → `connectSession` → `getFriends`) và không bao giờ tạo ra luồng `detach()` mất kiểm soát.
- **Lợi ích 3:** Trong `TcpChatClient`, `m_requestMutex` bảo vệ việc gửi yêu cầu đồng bộ (`SendAndWaitResponse` dùng `m_responseEvent`), tránh hai request đè phản hồi của nhau trên cùng một socket TCP.

---

## 6. Kiểm tra dữ liệu đầu vào (Validation) & Bảo mật (Security)

1. **Không dùng `AddHostObjectToScript`:** Không phơi bày đối tượng COM hay hàm hệ thống tùy ý ra JavaScript. Mọi tương tác bắt buộc đi qua danh sách lệnh cố định (`ready`, `login`, `register`, `connect`, `disconnect`, `logout`, `getFriends`, `loadMessages`, `sendMessage`) trong `WebBridge::HandleWebMessage`.
2. **Kiểm tra ký tự phá giao thức (`HasProtocolForbiddenChars`):** Vì giao thức `SvcEcho` phân cách trường bằng `|` và kết thúc gói tin bằng `\n`, `WebBridge` từ chối mọi `username`, `password`, `receiver`, `content` chứa `|`, `\r` hoặc `\n` để ngăn **Protocol Injection**.
3. **Khóa điều hướng Origin (`add_NavigationStarting`):** `WebViewHost` hủy (`args->put_Cancel(TRUE)`) mọi điều hướng không bắt đầu bằng `https://appassets.local/`.
4. **Chống XSS phía Frontend:** `ui.js` luôn gán dữ liệu người dùng bằng `.textContent` thay vì `.innerHTML`.
5. **Tắt DevTools ở bản Release:** `settings->put_AreDevToolsEnabled(FALSE)` khi build không có `_DEBUG`, đồng thời tắt hộp thoại `alert()`/`confirm()` mặc định của trình duyệt (`put_AreDefaultScriptDialogsEnabled(FALSE)`).

---

## 7. Giải phóng tài nguyên khi đóng ứng dụng (`MainDlg::OnDestroy`)

Thứ tự dọn dẹp trong `Application/Native/MainDlg.cpp` rất quan trọng để không xảy ra deadlock hay truy cập bộ nhớ sau khi giải phóng:

```cpp
void CMainDlg::OnDestroy() {
    if (m_bridge) {
        m_bridge->Shutdown(); // 1. Gỡ observer, dừng worker thread
        m_bridge.reset();
    }
    m_tcpClient.Shutdown();   // 2. Đóng socket TCP (unblock select/recv), join ReceiverLoop, WSACleanup
    m_webViewHost.Shutdown(); // 3. Gỡ event token WebView2, Close() controller, Reset ComPtr
    CDialogEx::OnDestroy();
}
```

Cũng lưu ý `CMainDlg::PreTranslateMessage` trả về `FALSE` cho phím `VK_RETURN` và `VK_ESCAPE` để phím **Enter** gửi tin nhắn trong WebView2 thay vì bị MFC dialog chặn và đóng cửa sổ!
