# C++ Windows IPC, Socket & Windows Service Chat Application (MFC)

This repository documents a progressive learning path for building Windows chat applications in C++ / MFC, covering Inter-Process Communication (IPC), network programming (UDP/TCP Sockets), and Windows Services.

**The main objective of this repository is [`BaiTapTuan678_ConsoleWindowService`](./BaiTapTuan678_ConsoleWindowService/)** — a complete Client–Server chat system powered by a Windows Service, featuring two independent desktop clients (a classic MFC client and a modern HTML/CSS client embedded via WebView2).

---

## Weekly Project Overview

### Weeks 1–3: Inter-Process Communication (IPC) with MFC ChatApp
- **`BaiTapTuan123_ChatAppWindowMessage/`**
  - A peer-to-peer MFC chat application (`MFCApplication1` and `MFCApplication2`) using **Windows Messages** to exchange messages between two local processes.
- **`BaiTapTuan123_ChatAppNamedPipe/`**
  - A peer-to-peer MFC chat application (`MFCApplication1` and `MFCApplication2`) using **Named Pipes** with background worker threads for inter-process communication.

### Week 4: Peer-to-Peer Socket Networking with MFC ChatApp
- **`BaiTapTuan4_ChatAppUDP/`**
  - A peer-to-peer MFC chat application (`MFCApplication1` ↔ `MFCApplication2`) communicating over **UDP Sockets** (Winsock2).
- **`BaiTapTuan4_ChatAppTCP/`**
  - A peer-to-peer MFC chat application (`MFCApplication1` ↔ `MFCApplication2`) communicating over **TCP Sockets** (Winsock2) using symmetric send/receive ports (`12226` ↔ `22126`).

### Week 5: Introduction to Windows Services (Echo Client–Server)
Week 5 consists of two paired projects following the **Client–Server** model:
- **`BaiTapTuan5_ConsoleServerEcho/` *(Server)***: A Windows Service (`SvcEcho2`) implementing a TCP Echo Server listening on port `5555`.
- **`BaiTapTuan5_TestWindowService/` *(Client)***: An MFC desktop client that connects over TCP to send messages and verify echo responses from the Windows Service.

---

## Main Project: `BaiTapTuan678_ConsoleWindowService/`

This is the capstone project of the repository, combining a Windows Service, multi-threaded Winsock2 TCP networking, SQLite persistence, and two interchangeable desktop clients:

```text
BaiTapTuan678_ConsoleWindowService/
├── Server/
│   └── WindowsService/         # Windows Service TCP Chat Server (SvcEcho, port 9999, SQLite, MD5)
├── Client/
│   ├── MFCApplication1/        # Client 1: Original C++ MFC desktop interface
│   └── MFCApplication1-CSS/    # Client 2: HTML/CSS/JS interface via WebView2 + C++ native backend
├── Flow/                       # Architecture and workflow diagrams (Login, SendMessage, Client-Server)
└── README.md                   # Detailed build, service setup, and usage instructions
```

### Key Features of `BaiTapTuan678_ConsoleWindowService`
- **Server (`Server/WindowsService` — `SvcEcho`)**:
  - Runs in the background under the Windows Service Control Manager (SCM).
  - Supports multiple concurrent clients using multi-threaded TCP handling (one thread per client).
  - Handles user registration and authentication (with MD5 password hashing) and stores accounts and chat history in SQLite.
  - Tracks real-time Online/Offline presence and relays messages between connected clients.
- **Client 1 (`Client/MFCApplication1`)**:
  - The original native MFC desktop chat application communicating directly with `SvcEcho`.
- **Client 2 (`Client/MFCApplication1-CSS`)**:
  - An independent desktop client implementing the same business logic and TCP protocol as `MFCApplication1`, powered by **Microsoft Edge WebView2** for a modern HTML/CSS/JavaScript interface.
  - Can run alongside `MFCApplication1` to chat in real time through the same `SvcEcho` server.
  - Includes a dedicated learning guide covering HTML, CSS, and C++–WebView2 integration in `Client/MFCApplication1-CSS/Documentation/`.
  - This entire project was generated using AI through prompt-driven development, serving as a hands-on learning experiment in leveraging AI for software engineering without writing code manually.

---

## Development Environment
- **IDE / Compiler:** Visual Studio 18 (`PlatformToolset v145`), C++ MFC, Windows SDK `10.0`.
- **Libraries:** Winsock2 (`ws2_32.lib`), SQLite Amalgamation, Microsoft Edge WebView2 SDK (for `MFCApplication1-CSS`).
- **Operating System:** Windows 10 / Windows 11.

> For detailed instructions on building, installing the Windows Service (`SvcEcho`), and running the applications, see [`BaiTapTuan678_ConsoleWindowService/README.md`](./BaiTapTuan678_ConsoleWindowService/README.md).