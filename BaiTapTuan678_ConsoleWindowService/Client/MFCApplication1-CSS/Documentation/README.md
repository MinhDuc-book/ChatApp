# MFCApplication1-CSS — Ứng dụng TCP Chat Desktop với Giao diện HTML/CSS & WebView2

## 1. Tổng quan dự án

`MFCApplication1-CSS` là **ứng dụng Client thứ hai** thuộc bài tập `BaiTapTuan678_ConsoleWindowService`, tồn tại song song và độc lập với ứng dụng gốc `MFCApplication1`.

Ứng dụng kết hợp:
- **Backend C++ Native (MFC + Winsock2)**: Giữ nguyên toàn bộ nghiệp vụ, giao thức TCP (`127.0.0.1:9999`), khung gói tin phân cách bởi `\n` và `|`, đồng thời tương thích 100% với **Windows Service `SvcEcho`** mà không cần sửa Server.
- **Frontend HTML5 / CSS3 / JavaScript (nhúng qua Microsoft Edge WebView2)**: Xây dựng giao diện desktop hiện đại dựa trên hệ thống thiết kế sinh tự động từ **UI/UX Pro Max** (`design-system/mfcapplication1-css/MASTER.md` và `tokens.css`).

Hai client (`MFCApplication1` và `MFCApplication1-CSS`) có thể chạy đồng thời, đăng nhập hai tài khoản khác nhau và nhắn tin thời gian thực qua cùng một Windows Service `SvcEcho`.

---

## 2. Cấu trúc thư mục

```text
MFCApplication1-CSS/
├── MFCApplication1-CSS.slnx                 # Solution Visual Studio 18
├── MFCApplication1-CSS.vcxproj              # Project C++ MFC + WebView2 + Post-build copy WebUI
├── MFCApplication1-CSS.vcxproj.filters      # Bộ lọc thư mục trong Solution Explorer
├── packages.config                          # Khai báo gói NuGet Microsoft.Web.WebView2
├── packages/
│   └── Microsoft.Web.WebView2.1.0.4370.26/  # SDK WebView2 (WebView2.h, WebView2Loader.dll)
├── design-system/
│   └── mfcapplication1-css/
│       ├── MASTER.md                        # Tài liệu Design System (UI/UX Pro Max)
│       ├── tokens.json                      # W3C Design Tokens JSON
│       └── tokens.css                       # CSS Custom Properties gốc
├── Application/
│   ├── Native/                              # C++ MFC host & lớp mạng TCP Winsock2
│   │   ├── ChatApp.h / ChatApp.cpp          # Entry point CWinApp + AfxOleInit (COM STA)
│   │   ├── MainDlg.h / MainDlg.cpp          # Cửa sổ MFC host WebView2 & quản lý vòng đời
│   │   ├── TcpChatClient.h / .cpp           # Giao tiếp TCP (Action 1..6 + push events)
│   │   ├── pch.h / pch.cpp, framework.h, targetver.h, resource.h
│   │   ├── MFCApplication1-CSS.rc, res/
│   ├── Integration/                         # Cầu nối Native C++ <-> WebView2
│   │   ├── JsonUtil.h / JsonUtil.cpp        # Chuyển đổi UTF-8/UTF-16, escape & parse JSON
│   │   ├── WebViewHost.h / WebViewHost.cpp  # Khởi tạo WebView2, Virtual Host, bảo mật origin
│   │   └── WebBridge.h / WebBridge.cpp      # Định tuyến & validate lệnh JS <-> C++
│   └── WebUI/                               # Giao diện người dùng HTML/CSS/JS
│       ├── index.html                       # Cấu trúc giao diện Auth & Chat App Shell
│       ├── css/
│       │   ├── tokens.css                   # Biến CSS (màu sắc, font, spacing, shadow)
│       │   ├── base.css                     # Reset, typography, focus-visible, reduced-motion
│       │   ├── layout.css                   # Bố cục CSS Grid & Flexbox
│       │   └── components.css               # Nút, input, sidebar, message bubble, banner
│       ├── js/
│       │   ├── bridge.js                    # API gọi postMessage sang C++ & lắng nghe sự kiện
│       │   ├── state.js                     # Quản lý trạng thái giao diện client
│       │   ├── ui.js                        # Render DOM an toàn (textContent)
│       │   └── app.js                       # Gắn sự kiện người dùng và điều phối ứng dụng
│       └── assets/
│           └── icons.svg                    # Bộ icon SVG vector (không dùng emoji)
└── Documentation/                           # Tài liệu học tập & kỹ thuật bằng tiếng Việt
    ├── README.md
    ├── ARCHITECTURE.md
    ├── HTML_CSS_GUIDE.md
    ├── IMPLEMENTATION_GUIDE.md
    ├── CPP_WEB_INTEGRATION.md
    └── TROUBLESHOOTING.md
```

---

## 3. Công nghệ sử dụng

| Lớp | Công nghệ | Vai trò |
|---|---|---|
| Native Host | C++17, MFC (`UseOfMfc=Dynamic`), Win32 API | Tạo cửa sổ ứng dụng Windows và quản lý vòng đời tiến trình |
| Networking | Winsock2 (`ws2_32.lib`), `select()`, `std::thread` | Kết nối TCP tới `127.0.0.1:9999` theo đúng giao thức của `SvcEcho` |
| Web Rendering | Microsoft Edge WebView2 SDK `1.0.4370.26` + WRL (`<wrl.h>`) | Nhúng trình duyệt Chromium hiện đại vào cửa sổ MFC |
| Frontend | HTML5, CSS3 (Grid, Flexbox, Custom Properties), Vanilla JavaScript | Giao diện đăng nhập, danh sách bạn bè, khung chat, thông báo |
| Design System | UI/UX Pro Max (`Minimalism & Swiss Style`, Density 7/10) | Chuẩn hóa bảng màu, typography, spacing, tương phản và khả năng truy cập |

---

## 4. Yêu cầu môi trường (Prerequisites)

1. **Visual Studio 18** với bộ công cụ **Desktop development with C++** (`PlatformToolset = v145`, **Windows SDK `10.0`**) và thành phần **C++ MFC**.
2. **Microsoft Edge WebView2 Runtime** (được cài sẵn trên Windows 10/11 hiện đại; kiểm tra tại `C:\Program Files (x86)\Microsoft\EdgeWebView\Application`).
3. **Gói NuGet WebView2 SDK** đã được đặt sẵn tại `packages\Microsoft.Web.WebView2.1.0.4370.26\` trong thư mục dự án (không cần tải thêm khi mở solution).
4. **Windows Service `SvcEcho`** thuộc `Server\WindowsService\` đã được cài đặt và khởi động để chạy trò chuyện thực tế.

---

## 5. Cách mở và biên dịch (Build) trong Visual Studio

### Cách 1: Bằng giao diện Visual Studio
1. Mở file `BaiTapTuan678_ConsoleWindowService\Client\MFCApplication1-CSS\MFCApplication1-CSS.slnx`.
2. Chọn cấu hình **Debug** hoặc **Release** và nền tảng **x64** (hoặc **x86**).
3. Chọn **Build -> Build Solution** (`Ctrl + Shift + B`).
4. Post-Build Event tự động sao chép toàn bộ thư mục `Application\WebUI\` vào thư mục đầu ra (`x64\Debug\WebUI\` hoặc `x64\Release\WebUI\`) cùng với `WebView2Loader.dll`.

### Cách 2: Bằng dòng lệnh MSBuild
```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" `
  "D:\AAMduwccc\project\C++\TestMFC_Copy\BaiTapTuan678_ConsoleWindowService\Client\MFCApplication1-CSS\MFCApplication1-CSS.slnx" `
  /t:Rebuild /p:Configuration=Debug /p:Platform=x64 /m
```

File thực thi đầu ra (mặc định `Debug|x64`):
`x64\Debug\MFCApplication1-CSS.exe`

---

## 6. Cách chạy và kết nối với Windows Service `SvcEcho`

1. **Khởi động Windows Service `SvcEcho`** (mở **CMD với quyền Administrator**):
   ```cmd
   sc start SvcEcho
   sc query SvcEcho
   ```
   Đảm bảo `STATE` là `4  RUNNING`. (Xem `BaiTapTuan678_ConsoleWindowService\README.md` nếu cần cập nhật đường dẫn hoặc cài lại service.)
2. **Chạy `MFCApplication1-CSS.exe`**:
   - Mở trực tiếp `x64\Debug\MFCApplication1-CSS.exe` (hoặc nhấn `F5` trong Visual Studio).
   - Ứng dụng tự xác định thư mục `WebUI\` theo đường dẫn file `.exe` nên **không phụ thuộc vào thư mục làm việc hiện tại (working directory)**.
3. **Đăng ký / Đăng nhập & Nhắn tin**:
   - Ở màn hình khởi đầu, chọn tab **Đăng ký** để tạo tài khoản mới (Action `2`) hoặc **Đăng nhập** bằng tài khoản sẵn có (Action `1`).
   - Sau khi đăng nhập thành công, ứng dụng tự mở phiên TCP liên tục tới `127.0.0.1:9999`, gửi Action `6` để đăng ký socket trực tuyến và Action `5` để tải danh sách bạn bè.
   - Chọn một người bạn ở cột trái để tải lịch sử tin nhắn (Action `4`), nhập nội dung và nhấn **Enter** hoặc nút **Gửi** (Action `3`).
   - Bạn có thể mở thêm một cửa sổ `MFCApplication1.exe` (bản MFC gốc) hoặc thêm một cửa sổ `MFCApplication1-CSS.exe` khác đăng nhập tài khoản thứ hai để nhắn tin hai chiều theo thời gian thực.

---

## 7. Lộ trình đọc tài liệu học tập

- Đọc [ARCHITECTURE.md](ARCHITECTURE.md) để hiểu bức tranh tổng thể và luồng dữ liệu 2 chiều giữa WebUI, WebView2, C++ và `SvcEcho`.
- Đọc [HTML_CSS_GUIDE.md](HTML_CSS_GUIDE.md) để học HTML và CSS từ cơ bản đến nâng cao qua chính mã nguồn của dự án này.
- Đọc [IMPLEMENTATION_GUIDE.md](IMPLEMENTATION_GUIDE.md) để xem từng thành phần giao diện được xây dựng từng bước ra sao.
- Đọc [CPP_WEB_INTEGRATION.md](CPP_WEB_INTEGRATION.md) để nắm kỹ thuật tích hợp WebView2, `postMessage`, đa luồng và bảo mật trong C++.
- Tra cứu [TROUBLESHOOTING.md](TROUBLESHOOTING.md) khi gặp lỗi build, WebView2 hoặc kết nối TCP.
