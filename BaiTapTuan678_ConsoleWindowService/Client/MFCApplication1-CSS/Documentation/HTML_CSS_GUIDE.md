# Hướng dẫn học HTML & CSS thực chiến qua dự án MFCApplication1-CSS

Tài liệu này dạy các kiến thức cốt lõi của **HTML** và **CSS** dựa trực tiếp trên mã nguồn thật trong thư mục `Application/WebUI/` của dự án `MFCApplication1-CSS`. Mỗi khái niệm đều có: định nghĩa ngắn gọn, trích đoạn mã thật, vị trí file, giải thích cách hoạt động, lý do thiết kế và cách tự thử chỉnh sửa để thấy kết quả ngay.

---

# PHẦN A: NỀN TẢNG HTML

## 1. Cấu trúc tài liệu HTML (Document Structure)

**Khái niệm:** Mọi trang HTML5 bắt đầu bằng `<!DOCTYPE html>`, thẻ gốc `<html lang="vi">`, phần `<head>` (khai báo bảng mã, tiêu đề, liên kết file CSS) và phần `<body>` (toàn bộ nội dung hiển thị + nạp script JS).

**Ví dụ thật** — File: `Application/WebUI/index.html` (dòng 1–12):
```html
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <title>MFCApplication1-CSS — TCP Chat Client</title>
  <link rel="stylesheet" href="css/tokens.css" />
  <link rel="stylesheet" href="css/base.css" />
  <link rel="stylesheet" href="css/layout.css" />
  <link rel="stylesheet" href="css/components.css" />
</head>
```

- **Tác dụng:** `UTF-8` đảm bảo hiển thị đúng tiếng Việt; thứ tự 4 thẻ `<link>` rất quan trọng: `tokens.css` phải nạp đầu tiên để các biến `--color-*` tồn tại trước khi `base.css`, `layout.css` và `components.css` dùng tới.
- **Thử chỉnh sửa:** Nếu bạn đưa `components.css` lên trước `tokens.css`, trình duyệt vẫn áp dụng biến ở `:root`, nhưng nếu ghi đè style giữa `base.css` và `components.css`, thứ tự sau sẽ thắng thứ tự trước (Cascade).

---

## 2. Semantic HTML (Thẻ ngữ nghĩa)

**Khái niệm:** Thay vì dùng `<div>` cho mọi thứ, HTML5 cung cấp các thẻ mang ý nghĩa cấu trúc như `<main>`, `<aside>`, `<section>`, `<header>`, `<nav>`, `<footer>`, `<article>`.

**Ví dụ thật** — File: `Application/WebUI/index.html` (dòng 68–118):
```html
<div id="chat-view" class="app-shell is-hidden">
  <aside class="sidebar" aria-label="Danh sach ban be va trang thai ket noi">
    ...
    <nav id="friend-list" class="sidebar__friends" role="listbox" aria-label="Danh sach ban be"></nav>
    <footer class="sidebar__footer">...</footer>
  </aside>

  <section class="chat-pane" aria-label="Khung tro chuyen">
    <header class="chat-header">...</header>
    ...
  </section>
</div>
```
Và mỗi tin nhắn được tạo bằng `<article>` trong `Application/WebUI/js/ui.js` (hàm `createMessageNode`):
```js
const row = document.createElement('article');
row.className = 'message-row ' + (msg.isMe ? 'message-row--out' : 'message-row--in');
```

- **Tại sao chọn cách này?** Giúp code dễ đọc (nhìn tên thẻ biết ngay cột phụ `<aside>`, vùng chat `<section>`, từng tin nhắn `<article>`) và hỗ trợ tốt trình đọc màn hình (screen reader) + điều hướng bàn phím.

---

## 3. Phần tử (Elements), Thuộc tính (Attributes) và Form / Input / Button

**Khái niệm:** Một thẻ HTML gồm tên thẻ và các thuộc tính (`id`, `class`, `type`, `for`, `placeholder`, `disabled`, `autocomplete`). Thẻ `<form>` gom các `<input>` và `<button type="submit">` để hỗ trợ nhấn phím **Enter** tự động gửi form.

**Ví dụ thật** — File: `Application/WebUI/index.html` (dòng 35–48):
```html
<form id="login-form" class="form-stack" novalidate>
  <div class="form-field">
    <label class="form-label" for="login-username">Ten dang nhap</label>
    <input id="login-username" class="text-input" type="text" autocomplete="username" placeholder="Nhap ten tai khoan..." required />
  </div>
  <div class="form-field">
    <label class="form-label" for="login-password">Mat khau</label>
    <input id="login-password" class="text-input" type="password" autocomplete="current-password" placeholder="Nhap mat khau..." required />
  </div>
  <button id="btn-login-submit" class="btn btn--primary btn--full" type="submit">
    Dang nhap &amp; Ket noi TCP
  </button>
</form>
```

- **Giải thích chi tiết:**
  - `for="login-username"` nối `<label>` với `<input id="login-username">` → bấm vào chữ nhãn cũng tự focus vào ô nhập.
  - `type="password"` tự che mật khẩu thành dấu chấm tròn.
  - `novalidate` tắt popup kiểm tra mặc định xấu xí của trình duyệt để JS hiển thị thông báo lỗi đẹp hơn trong `#auth-alert`.
  - Ở thanh chat (`#composer-form`), `disabled` trên `<input id="message-input">` và `<button id="btn-send">` khóa nhập liệu khi chưa chọn bạn bè hoặc đang mất kết nối TCP.
- **Thử chỉnh sửa:** Đổi `type="password"` thành `type="text"` ở `#login-password` sẽ làm mật khẩu hiện rõ ký tự.

---

## 4. Cấu trúc DOM (Document Object Model) và Cập nhật động

**Khái niệm:** Trình duyệt chuyển file HTML thành một cây đối tượng gọi là **DOM**. JavaScript có thể tìm nút (`document.getElementById`), tạo phần tử mới (`document.createElement`) và gắn vào cây (`appendChild`).

**Ví dụ thật** — File: `Application/WebUI/js/ui.js` (hàm `renderMessages`):
```js
const frag = document.createDocumentFragment();
list.forEach((msg) => frag.appendChild(createMessageNode(msg)));
dom.chatMessages.appendChild(frag);
dom.chatMessages.scrollTop = dom.chatMessages.scrollHeight;
```

- **Tại sao dùng `DocumentFragment` và `textContent`?**
  - `DocumentFragment` gom toàn bộ tin nhắn vào bộ nhớ rồi gắn 1 lần duy nhất vào DOM, tránh trình duyệt phải tính lại layout nhiều lần.
  - Dùng `bubble.textContent = msg.content` thay vì `innerHTML` để nếu ai đó gửi `<script>alert(1)</script>`, nó chỉ hiện đúng như văn bản thường chứ không bao giờ thực thi mã độc (chống XSS).

---

## 5. Thuộc tính Accessibility (ARIA)

**Khái niệm:** Các thuộc tính `aria-*` và `role` giúp người dùng bàn phím và công cụ hỗ trợ hiểu trạng thái động của ứng dụng web.

**Ví dụ thật** — File: `Application/WebUI/index.html`:
```html
<span id="connection-pill" class="status-pill" data-status="disconnected" role="status" aria-live="polite">
  Chua ket noi
</span>
```
```html
<div id="chat-messages" class="chat-messages" role="log" aria-live="polite" aria-label="Lich su tin nhan">
```
```html
<button id="btn-logout" class="btn btn--icon" type="button" title="Dang xuat" aria-label="Dang xuat">
  <svg class="icon icon--sm"><use href="assets/icons.svg#icon-logout"></use></svg>
</button>
```

- **Tác dụng:**
  - `aria-label` bắt buộc phải có trên các nút chỉ có icon SVG (như nút Đăng xuất `#btn-logout`), vì không có chữ hiển thị bên trong.
  - `aria-hidden="true"` đặt trên các biểu tượng trang trí để không gây nhiễu.
  - `role="log"` + `aria-live="polite"` thông báo khi có tin nhắn mới thêm vào khung chat.

---

# PHẦN B: NỀN TẢNG CSS

## 6. Cú pháp CSS, Selectors, Classes và IDs

**Khái niệm:** Một quy tắc CSS gồm **Bộ chọn (Selector)** và **Khối khai báo (`property: value;`)**.
- `.ten-class` chọn theo lớp (tái sử dụng nhiều nơi, **nên dùng cho styling**).
- `#ten-id` chọn duy nhất 1 phần tử (trong dự án này `#id` chủ yếu dùng cho JavaScript truy xuất DOM, còn CSS dùng `.class`).
- `[data-status="connected"]` chọn theo thuộc tính dữ liệu (Attribute Selector).

**Ví dụ thật** — File: `Application/WebUI/css/components.css`:
```css
.status-pill[data-status="connected"] {
  background-color: var(--color-success-soft);
  color: var(--color-success);
}
```
- **Tại sao chọn cách này?** Trong `ui.js`, chỉ cần đổi 1 dòng `dom.connectionPill.setAttribute('data-status', s.connectionStatus)` là toàn bộ màu nền, màu chữ và chấm tròn của thanh trạng thái tự đổi theo CSS mà không phải xóa/thêm 4 class khác nhau.

---

## 7. CSS Variables (Custom Properties)

**Khái niệm:** Biến CSS khai báo bằng `--ten-bien` trong `:root` và gọi lại bằng `var(--ten-bien)`.

**Ví dụ thật** — File: `Application/WebUI/css/tokens.css`:
```css
:root {
  --color-primary: #0F172A;
  --color-accent: #0369A1;
  --color-background: #F8FAFC;
  --color-border: #E2E8F0;
  --sidebar-width: 292px;
  --space-md: 16px;
}
```
- **Tại sao chọn cách này?** Toàn bộ bảng màu được sinh từ **UI/UX Pro Max** (`MASTER.md`). Khi muốn đổi màu chủ đạo từ xanh `#0369A1` sang màu khác (ví dụ `#2563EB`), bạn chỉ cần sửa **1 dòng duy nhất** ở `tokens.css`, mọi nút bấm, bong bóng tin nhắn gửi và badge chưa đọc sẽ tự cập nhật đồng bộ.
- **Thử chỉnh sửa:** Đổi `--sidebar-width: 292px;` thành `340px;` rồi build/chạy lại — cột danh sách bạn bè sẽ rộng ra ngay lập tức.

---

## 8. Box Model: Content, Padding, Border, Margin, Width & Height

**Khái niệm:** Mọi phần tử HTML là một hình hộp gồm 4 lớp từ trong ra ngoài: **Content → Padding → Border → Margin**.

**Ví dụ thật** — File: `Application/WebUI/css/base.css` và `css/components.css`:
```css
/* base.css */
*,
*::before,
*::after {
  box-sizing: border-box;
}

/* components.css */
.message-bubble {
  padding: 10px 14px;
  border-radius: var(--radius-lg);
}
.message-row--in .message-bubble {
  border: 1px solid var(--color-border);
}
```
- **Giải thích:** `box-sizing: border-box` khiến `width: 100%` đã **bao gồm cả padding và border**, giúp ô nhập liệu `.text-input` không bao giờ bị tràn ra khỏi khung chứa.
- `padding: 10px 14px` tạo khoảng thở bên trong bong bóng tin nhắn (10px trên/dưới, 14px trái/phải); `margin-bottom: 4px` trên `.message-meta` tạo khoảng tách bên ngoài giữa dòng tên/giờ và bong bóng.

---

## 9. CSS Grid (Bố cục 2 chiều)

**Khái niệm:** CSS Grid chia vùng chứa thành hàng và cột. Rất mạnh cho bố cục khung ứng dụng tổng thể.

**Ví dụ thật 1 — App Shell 2 cột** — File: `Application/WebUI/css/layout.css`:
```css
.app-shell {
  display: grid;
  grid-template-columns: var(--sidebar-width) minmax(0, 1fr);
  height: 100vh;
  width: 100vw;
  overflow: hidden;
}
```
- **Giải thích từng dòng:**
  - `grid-template-columns: var(--sidebar-width) minmax(0, 1fr)`: Cột trái cố định `292px`, cột phải chiếm toàn bộ phần còn lại (`1fr`). Dùng `minmax(0, 1fr)` thay vì `1fr` đơn thuần để cột phải không bao giờ bị kéo giãn ngang khi có tin nhắn rất dài không dấu cách!
  - `height: 100vh; overflow: hidden`: Khóa khung ứng dụng vừa khít chiều cao cửa sổ Windows (100% viewport height), không tạo thanh cuộn ngoài ý muốn.

**Ví dụ thật 2 — Căn giữa hoàn hảo màn hình Login** — File: `Application/WebUI/css/layout.css`:
```css
.auth-screen {
  display: grid;
  place-items: center;
  min-height: 100vh;
}
```
- Chỉ 2 dòng `display: grid; place-items: center;` giúp thẻ đăng nhập `.auth-card` luôn nằm chính giữa cửa sổ cả chiều ngang lẫn chiều dọc dù người dùng phóng to hay thu nhỏ cửa sổ MFC.

---

## 10. Flexbox (Bố cục 1 chiều) — Trái tim của khung chat

**Khái niệm:** Flexbox sắp xếp các phần tử con theo 1 trục (hàng `row` hoặc cột `column`) và cho phép phần tử co giãn tự động.

**Ví dụ thật — Cố định Header & Ô nhập tin, chỉ cuộn vùng tin nhắn** — File: `Application/WebUI/css/layout.css`:
```css
.chat-pane {
  display: flex;
  flex-direction: column;
  min-width: 0;
  min-height: 0;
}

.chat-header {
  height: var(--header-height);
  flex-shrink: 0;
}

.chat-messages {
  flex: 1;
  min-height: 0;
  overflow-y: auto;
  display: flex;
  flex-direction: column;
  gap: var(--space-sm);
}

.chat-composer {
  flex-shrink: 0;
}
```
- **Tại sao thiết kế như vậy?**
  - `.chat-pane` dùng `display: flex; flex-direction: column` xếp dọc 3 khối: Header → Danh sách tin nhắn → Ô nhập tin.
  - `flex-shrink: 0` giữ Header và Ô nhập tin không bị bóp nhỏ khi tin nhắn nhiều lên.
  - `flex: 1` trên `.chat-messages` giúp vùng lịch sử chiếm trọn phần không gian trống ở giữa.
  - `min-height: 0` + `overflow-y: auto` là "bí quyết" quan trọng của Flexbox: nếu thiếu `min-height: 0`, trình duyệt không thu nhỏ container xuống dưới chiều cao nội dung và thanh cuộn sẽ không xuất hiện!
- **Căn trái / căn phải tin nhắn bằng Flexbox** — File: `Application/WebUI/css/components.css`:
```css
.message-row--in {
  align-self: flex-start;
  align-items: flex-start;
}
.message-row--out {
  align-self: flex-end;
  align-items: flex-end;
}
```
  Chỉ cần đổi `align-self` trong flex container `.chat-messages`, tin nhắn nhận tự dạt sang trái (`flex-start`) và tin nhắn gửi tự dạt sang phải (`flex-end`).

---

## 11. Positioning (`relative` và `absolute`)

**Khái niệm:** Đặt `position: relative` trên phần tử cha làm gốc tọa độ, sau đó đặt `position: absolute` trên phần tử con để ghim chính xác vị trí (ví dụ: chấm xanh Online ở góc dưới-phải avatar, icon kính lúp nằm trong ô tìm kiếm).

**Ví dụ thật** — File: `Application/WebUI/css/components.css`:
```css
.avatar {
  position: relative;
  width: 36px;
  height: 36px;
  border-radius: 50%;
}

.presence-dot {
  position: absolute;
  right: -1px;
  bottom: -1px;
  width: 11px;
  height: 11px;
  border-radius: 50%;
  border: 2px solid var(--color-card);
}
```
- **Thử chỉnh sửa:** Nếu đổi `bottom: -1px;` thành `top: -1px;`, chấm trạng thái online sẽ nhảy lên góc trên-phải của avatar.

---

## 12. Typography, Màu sắc, Viền và Đổ bóng (Borders & Shadows)

**Ví dụ thật** — File: `Application/WebUI/css/tokens.css` & `components.css`:
- **Typography:** Tiêu đề dùng `--font-heading`, thân chữ dùng `--font-body`, địa chỉ `127.0.0.1:9999` dùng `--font-mono` (monospace giúp các chữ số thẳng hàng, dễ đọc).
- **Tương phản màu (Contrast):** Nền bong bóng gửi `#0369A1` với chữ trắng `#FFFFFF` đạt tỷ lệ tương phản ~5.9:1 (vượt chuẩn WCAG AA 4.5:1).
- **Border Radius tạo dáng bong bóng:**
  ```css
  .message-row--in .message-bubble  { border-top-left-radius: 4px; }
  .message-row--out .message-bubble { border-top-right-radius: 4px; }
  ```
  Giảm bo góc ở 1 góc (4px thay vì 12px) tạo hình dạng "đuôi" bong bóng tinh tế mà không cần ảnh hay hack hình tam giác phức tạp.
- **Shadow tiết chế:** Dùng `--shadow-sm` cho bong bóng và `--shadow-lg` cho thẻ đăng nhập để tạo chiều sâu nhẹ kiểu Swiss Minimalism.

---

## 13. Pseudo-classes (`:hover`, `:focus`, `:focus-visible`, `:disabled`) & Pseudo-elements (`::before`, `::placeholder`)

**Ví dụ thật** — File: `Application/WebUI/css/components.css` & `base.css`:
```css
/* Pseudo-classes: phản hồi tương tác */
.btn--primary:hover:not(:disabled) {
  background-color: var(--color-accent-hover);
}
.btn:disabled {
  opacity: 0.55;
}
:focus-visible {
  outline: 2px solid var(--color-accent);
  outline-offset: 2px;
}

/* Pseudo-element: tạo chấm tròn trạng thái mà không cần thêm thẻ <span> trong HTML */
.status-pill::before {
  content: "";
  width: 8px;
  height: 8px;
  border-radius: 50%;
  background-color: currentColor;
}
```
- **Tại sao `background-color: currentColor` rất hay?** Chấm tròn `::before` tự động lấy đúng màu chữ `color` của `.status-pill` (xanh lá khi connected, vàng khi connecting, đỏ khi error) mà không phải viết lại màu cho chấm tròn!

---

## 14. Transitions, Animations & `prefers-reduced-motion`

**Ví dụ thật** — File: `Application/WebUI/css/components.css` & `base.css`:
```css
/* Transition mượt khi di chuột hoặc đổi trạng thái */
.friend-item {
  transition: background-color var(--transition-fast), border-color var(--transition-fast);
}

/* Keyframes animation tinh tế khi tin nhắn mới xuất hiện */
.message-row {
  animation: msgEnter 180ms ease-out;
}
@keyframes msgEnter {
  from { opacity: 0; transform: translateY(4px); }
  to   { opacity: 1; transform: translateY(0); }
}

/* Tôn trọng cài đặt giảm chuyển động của hệ điều hành Windows */
@media (prefers-reduced-motion: reduce) {
  *, *::before, *::after {
    animation-duration: 0.01ms !important;
    transition-duration: 0.01ms !important;
  }
}
```
- **Lưu ý hiệu năng:** Chỉ animate `opacity` và `transform` (được GPU tăng tốc), không bao giờ animate `width` hay `height` gây giật layout.

---

## 15. Responsive Design & Component-Based Styling

**Ví dụ thật** — File: `Application/WebUI/css/layout.css`:
```css
@media (max-width: 768px) {
  :root {
    --sidebar-width: 236px;
  }

  .chat-header,
  .chat-messages,
  .chat-composer {
    padding-left: var(--space-md);
    padding-right: var(--space-md);
  }
}
```
- Khi người dùng kéo hẹp cửa sổ `MFCApplication1-CSS` xuống gần mức tối thiểu (`760px`), Media Query tự thu gọn sidebar từ `292px` xuống `236px` và giảm padding ngang từ `24px` xuống `16px` để giữ khung chat rộng rãi và không bao giờ sinh thanh cuộn ngang.
- **Component-Based Styling (quy ước BEM-like):** Mỗi thành phần có tên gốc (`.friend-item`), phần tử con (`.friend-item__name`, `.friend-item__status`) và biến thể (`.btn--primary`, `.btn--secondary`, `.message-row--out`, `.is-active`) giúp CSS không bao giờ bị xung đột tên giữa các vùng giao diện.
