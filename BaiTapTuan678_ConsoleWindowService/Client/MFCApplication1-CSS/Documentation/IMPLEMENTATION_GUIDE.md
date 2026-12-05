# Hướng dẫn triển khai từng bước giao diện — MFCApplication1-CSS

Tài liệu này hướng dẫn từng bước cách giao diện của `MFCApplication1-CSS` được xây dựng từ cấu trúc **HTML**, trang trí bằng **CSS** cho tới gắn hành vi bằng **JavaScript**, giúp bạn hiểu rõ mối liên hệ giữa 3 lớp và tự tin mở rộng giao diện theo ý muốn.

---

## Bước 1: Tổ chức CSS theo 4 lớp (Layered Architecture)

Thay vì gom tất cả vào một file `style.css` khổng lồ khó bảo trì, giao diện chia làm 4 file trong `Application/WebUI/css/`:

1. `tokens.css` — **Nguồn sự thật duy nhất (Single Source of Truth)** cho màu sắc, font chữ, khoảng cách, bo góc và đổ bóng (sinh từ `design-system/mfcapplication1-css/MASTER.md`).
2. `base.css` — Thiết lập chuẩn toàn cục (`box-sizing: border-box`, typography, `:focus-visible`, scrollbar, `prefers-reduced-motion`).
3. `layout.css` — Dựng khung hình học cho hai màn hình `.auth-screen` và `.app-shell`.
4. `components.css` — Định kiểu từng widget cụ thể (tab, input, button, friend item, message bubble, status pill, banner).

---

## Bước 2: Chuyển đổi giữa màn hình Đăng nhập và màn hình Chat

Ở bản MFC gốc (`MFCApplication1`), ứng dụng mở lần lượt `CLoginDlg` / `CSigninDlg` rồi mới mở `CMFCApplication1Dlg`.
Ở `MFCApplication1-CSS`, cả hai màn hình cùng nằm trong `Application/WebUI/index.html` và bật/tắt tức thì bằng class `.is-hidden`:

- **HTML (`index.html`):**
  - `<main id="auth-view" class="auth-screen">` — mặc định hiện.
  - `<div id="chat-view" class="app-shell is-hidden">` — mặc định ẩn.
- **CSS (`base.css`):**
  ```css
  .is-hidden { display: none !important; }
  ```
- **JS (`ui.js` — `renderView()`):**
  ```js
  const isAuth = s.view === 'auth';
  dom.authView.classList.toggle('is-hidden', !isAuth);
  dom.chatView.classList.toggle('is-hidden', isAuth);
  ```
Khi C++ gửi về `{ type: "authResult", mode: "login", ok: true, username: "..." }`, `app.js` đổi `s.view = 'chat'` và gọi `AppUI.renderView()`, giao diện chuyển mượt sang màn hình chat mà không phải nạp lại trang.

---

## Bước 3: Xây dựng bố cục khung chat chính (App Shell)

### Trước khi áp dụng Grid + Flexbox (bố cục mặc định)
Nếu chỉ đặt `<aside>` và `<section>` liền nhau mà không có CSS layout, trình duyệt sẽ xếp chúng **chồng dọc lên nhau**, thanh nhập tin bị trôi khỏi màn hình khi lịch sử tin nhắn dài ra.

### Sau khi áp dụng CSS Grid + Flexbox (`Application/WebUI/css/layout.css`)
```css
.app-shell {
  display: grid;
  grid-template-columns: var(--sidebar-width) minmax(0, 1fr);
  height: 100vh;
  width: 100vw;
  overflow: hidden;
}

.chat-pane {
  display: flex;
  flex-direction: column;
  min-width: 0;
  min-height: 0;
}

.chat-messages {
  flex: 1;
  min-height: 0;
  overflow-y: auto;
  display: flex;
  flex-direction: column;
  gap: var(--space-sm);
}
```

**Kết quả:**
- Cột trái (`.sidebar`) cố định `292px`, phần danh sách bạn bè `.sidebar__friends` cuộn độc lập bên trong.
- Cột phải (`.chat-pane`) chiếm trọn phần còn lại; `.chat-header` cố định trên đỉnh, `.chat-composer` cố định dưới đáy, chỉ `.chat-messages` cuộn theo chiều dọc.

---

## Bước 4: Xây dựng bong bóng tin nhắn (Incoming vs Outgoing)

Mỗi tin nhắn gồm 2 thành phần: dòng thông tin meta (tên người gửi + thời gian `sentTime` từ SQLite) và khung nội dung `.message-bubble`.

- **JS tạo cấu trúc DOM (`Application/WebUI/js/ui.js` — `createMessageNode`):**
  ```js
  function createMessageNode(msg) {
    const row = document.createElement('article');
    row.className = 'message-row ' + (msg.isMe ? 'message-row--out' : 'message-row--in');

    const meta = document.createElement('div');
    meta.className = 'message-meta';
    const senderLabel = msg.isMe ? 'Ban' : msg.sender;
    meta.textContent = msg.sentTime ? `${senderLabel} · ${msg.sentTime}` : senderLabel;

    const bubble = document.createElement('div');
    bubble.className = 'message-bubble';
    bubble.textContent = msg.content;

    row.appendChild(meta);
    row.appendChild(bubble);
    return row;
  }
  ```
- **CSS phân biệt chiều đến / chiều đi (`Application/WebUI/css/components.css`):**
  ```css
  .message-row {
    display: flex;
    flex-direction: column;
    max-width: 72%;
    animation: msgEnter 180ms ease-out;
  }
  .message-row--in  { align-self: flex-start; align-items: flex-start; }
  .message-row--out { align-self: flex-end;   align-items: flex-end;   }

  .message-row--in .message-bubble {
    background-color: var(--color-bubble-in-bg);
    color: var(--color-bubble-in-fg);
    border: 1px solid var(--color-border);
    border-top-left-radius: 4px;
  }
  .message-row--out .message-bubble {
    background-color: var(--color-bubble-out-bg);
    color: var(--color-bubble-out-fg);
    border-top-right-radius: 4px;
  }
  ```
- **Liên kết với giao thức TCP:**
  - Khi gửi tin nhắn (`3|sender|receiver|content`), UI **không** tự vẽ giả ngay mà chờ server lưu SQLite và trả `OK_SEND|sender|receiver|content|sent_time` (giống hệt `MFCApplication1Dlg.cpp`), đảm bảo hiển thị đúng dấu thời gian `sent_time` do database sinh ra!

---

## Bước 5: Xây dựng khu vực nhập tin nhắn (Composer)

- **HTML (`Application/WebUI/index.html`):**
  ```html
  <form id="composer-form" class="composer-form" autocomplete="off">
    <label class="sr-only" for="message-input">Noi dung tin nhan</label>
    <input id="message-input" class="text-input composer-input" type="text" placeholder="Nhap tin nhan va nhan Enter de gui..." disabled />
    <button id="btn-send" class="btn btn--primary" type="submit" disabled>
      <svg class="icon icon--sm" aria-hidden="true"><use href="assets/icons.svg#icon-send"></use></svg>
      <span>Gui</span>
    </button>
  </form>
  ```
- **CSS (`components.css`):** `.composer-form` dùng `display: flex; gap: var(--space-sm);`, còn `.composer-input` dùng `flex: 1; min-width: 0;` để ô nhập tự kéo giãn hết chiều ngang và nhường chỗ cho nút **Gửi**.
- **JS (`app.js` & `ui.js`):**
  - `renderComposerState()` tự bật/tắt `disabled` dựa trên điều kiện `s.connectionStatus === 'connected' && Boolean(s.selectedFriend)`.
  - Bắt sự kiện `submit` của `<form>` (kích hoạt cả khi bấm nút **Gửi** lẫn khi nhấn phím **Enter**), kiểm tra ký tự cấm `|`, gọi `NativeBridge.sendMessage(s.selectedFriend, content)`, xóa trắng ô nhập và giữ focus vào `#message-input`.

---

## Bước 6: Hiển thị trạng thái kết nối TCP & Nút Ngắt/Kết nối lại

- **HTML (`index.html`):**
  ```html
  <div class="status-row">
    <span id="connection-pill" class="status-pill" data-status="disconnected" role="status" aria-live="polite">
      Chua ket noi
    </span>
    <button id="btn-toggle-connection" class="btn btn--secondary btn--sm" type="button">
      <svg class="icon icon--sm" aria-hidden="true"><use id="toggle-conn-icon" href="assets/icons.svg#icon-unplug"></use></svg>
      <span id="toggle-conn-label">Ngat ket noi</span>
    </button>
  </div>
  ```
- **CSS (`components.css`):** Dùng thuộc tính `data-status` với 4 trạng thái rõ ràng (`connected` xanh lá, `connecting` vàng cam, `error` đỏ, `disconnected` xám) kèm pseudo-element `::before` vẽ chấm tròn đồng màu.
- **JS (`ui.js` — `renderConnectionStatus`):** Khi C++ gửi sự kiện `connectionStatus`, giao diện cập nhật nhãn trạng thái, màu pill, đổi nút giữa **Ngắt kết nối** ↔ **Kết nối lại** và khóa/mở ô nhập tin nhắn tương ứng.

---

## Bước 7: Cập nhật UI khi có tin nhắn mới & trạng thái Online/Offline

1. **Có tin nhắn mới (`type: "messageReceived"` trong `app.js`):**
   - Luôn lưu tin nhắn vào `AppState.appendMessage(evt.sender, msg)`.
   - Nếu đang mở đúng cuộc trò chuyện với `evt.sender` → gọi ngay `AppUI.appendSingleMessage(msg)` và cuộn xuống cuối (`scrollTop = scrollHeight`).
   - Nếu đang mở người khác → gọi `AppState.markUnreadAndPromote(evt.sender)` (đẩy `evt.sender` lên đầu danh sách bạn bè giống cơ chế `InsertString(0, ...)` ở `MFCApplication1Dlg.cpp` + tăng badge số tin chưa đọc) và hiện `#notification-banner` (bấm vào banner sẽ nhảy thẳng sang cuộc trò chuyện với người gửi đó!).
2. **Bạn bè Online/Offline (`type: "presenceChanged"` trong `app.js`):**
   - Gọi `AppState.updatePresence(evt.username, evt.online)`.
   - Vẽ lại chấm xanh `.presence-dot.is-online` ở danh sách bạn bè và cập nhật dòng phụ đề `"Dang truc tuyen"` / `"Ngoai tuyen"` trên header nếu đang mở cuộc trò chuyện với người đó.
