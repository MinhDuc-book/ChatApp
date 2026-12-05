# BaiTapTuan678_ConsoleWindowService — MFC TCP Chat Client & Windows Service Server

## Overview

This assignment implements a client-server TCP chat application on Windows consisting of two independent Visual Studio C++ projects:

1. **Client (`MFCApplication1`)**: A Windows MFC GUI chat client providing user registration, login, friend list display with online (`+`) and unread (`-->`) indicators, chat history loading, and real-time messaging over TCP (`127.0.0.1:9999`).
2. **Server (`ConsoleWindowService`)**: A Windows Service (`SvcEcho`) that listens on TCP port `9999`, handles concurrent client connections, manages online sessions and presence broadcasts, hashes passwords with MD5, and persists users and chat messages in SQLite.

---

## Directory Structure

```text
BaiTapTuan678_ConsoleWindowService/
├── Client/
│   └── MFCApplication1/
│       ├── MFCApplication1.slnx
│       ├── MFCApplication1.vcxproj
│       ├── MFCApplication1.vcxproj.filters
│       ├── MFCApplication1.vcxproj.user
│       ├── MFCApplication1.cpp / .h
│       ├── MFCApplication1Dlg.cpp / .h
│       ├── LoginDlg.cpp / .h
│       ├── SignInDlg.cpp / .h
│       ├── pch.cpp / .h, framework.h, targetver.h, resource.h
│       ├── MFCApplication1.rc, MFCApplication1.aps
│       └── res/
│           ├── MFCApplication1.ico
│           └── MFCApplication1.rc2
├── Server/
│   └── WindowsService/
│       ├── ConsoleWindowService.slnx
│       ├── ConsoleWindowService.vcxproj
│       ├── ConsoleWindowService.vcxproj.filters
│       ├── ConsoleWindowService.vcxproj.user
│       ├── ConsoleWindowService.cpp / .h
│       ├── Action.h
│       ├── ActionHandler.cpp / .h
│       ├── ClientManager.cpp / .h
│       ├── DatabaseManager.cpp / .h
│       ├── md5.cpp / .h
│       ├── SignIn.h
│       └── Sample.mc, Sample.h, Sample.rc, Sample.res, Sample.dll, MSG00409.bin
├── Flow/
│   ├── FlowOfWindowServiceEcho.excalidraw.png
│   ├── FlowServerAndClient.png
│   ├── LoginFlow.excalidraw.png
│   └── SendMessage.excalidraw.png
└── README.md
```

---

## Prerequisites & Configuration Requirements

- **Visual Studio**: Configured for Visual Studio `18.0` (`.slnx` format), Platform Toolset `v145`, and Windows SDK `10.0`.
  - The **Client** project requires the **C++ MFC** component (`UseOfMfc = Dynamic`).
  - The **Server** project uses C++20 (`stdcpp20`) and Win32 Winsock2 / SCM / ATL (`atlstr.h`).
- **SQLite Amalgamation**: Both `.vcxproj` files reference SQLite (`sqlite3.c`, `sqlite3.h`, `sqlite3ext.h`) at:
  - Relative path: `..\..\..\..\..\sqlite-amalgamation-3530400\`
  - Additional Include Directory: `D:\AAMduwccc\project\sqlite-amalgamation-3530400`
- **Database File Path**: `Server\WindowsService\ConsoleWindowService.cpp` initializes SQLite using the path:
  - `D:\AAMduwccc\project\C++\usr.sql`
  - Ensure `D:\AAMduwccc\project\C++\` exists and is writable by the `LocalSystem` service account. The `users` and `messages` tables are created automatically on startup if they do not exist.
- **Network Port**: TCP port `9999` must be free on `localhost` (`127.0.0.1`).
- **Permissions**: Installing, starting, stopping, and deleting the Windows Service (`SvcEcho`) requires an **Administrator** command prompt.

---

## Opening and Building the Projects

Both projects are self-contained and can be opened and built independently.

### 1. Build the Client (`MFCApplication1`)

**In Visual Studio:**
1. Open `Client\MFCApplication1\MFCApplication1.slnx`.
2. Select a configuration (`Debug` or `Release`) and platform (`x64` or `x86`).
3. Click **Build -> Build Solution**.

**From Command Line (Developer Command Prompt / MSBuild):**
```powershell
msbuild Client\MFCApplication1\MFCApplication1.vcxproj /p:Configuration=Debug /p:Platform=x64
```

Default `Debug|x64` output:
`Client\MFCApplication1\x64\Debug\MFCApplication1.exe`

### 2. Build the Server (`ConsoleWindowService`)

**In Visual Studio:**
1. Open `Server\WindowsService\ConsoleWindowService.slnx`.
2. Select a configuration (`Debug` or `Release`) and platform (`x64` or `x86`).
3. Click **Build -> Build Solution**.

**From Command Line (Developer Command Prompt / MSBuild):**
```powershell
msbuild Server\WindowsService\ConsoleWindowService.vcxproj /p:Configuration=Debug /p:Platform=x64
```

Default `Debug|x64` output:
`Server\WindowsService\x64\Debug\ConsoleWindowService.exe`

---

## Running the Server and Client

### 1. Install and Start the Windows Service (`SvcEcho`)

Open PowerShell or Command Prompt **as Administrator**.

If `SvcEcho` was previously installed from an older directory path, stop and delete the old registration first:
```cmd
sc stop SvcEcho
sc delete SvcEcho
```

Install the service using the built executable's `install` command-line argument (handled by `SvcInstall()`):
```cmd
"D:\AAMduwccc\project\C++\TestMFC_Copy\BaiTapTuan678_ConsoleWindowService\Server\WindowsService\x64\Debug\ConsoleWindowService.exe" install
```

Start the service via Windows Service Control Manager (SCM):
```cmd
sc start SvcEcho
```

Check service status or stop/remove it when finished:
```cmd
sc query SvcEcho
sc stop SvcEcho
sc delete SvcEcho
```

> **Note:** Running `ConsoleWindowService.exe` without the `install` argument invokes `StartServiceCtrlDispatcher` and is intended to be started by the Windows Service Control Manager (`sc start SvcEcho` or `services.msc`), not interactively from a console window.

### 2. Run the MFC Chat Client

1. Verify that the `SvcEcho` service is running (`sc query SvcEcho`).
2. Launch `Client\MFCApplication1\x64\Debug\MFCApplication1.exe` (or start it from Visual Studio).
3. In the Login dialog:
   - Click **Sign In** to register a new account (username, password, verify password), or
   - Enter existing credentials and click **Log In**.
4. Select a user from the friend list on the left to load chat history and send messages.
   - Online friends are suffixed with `+`.
   - Friends with new incoming messages are prefixed with `-->` and moved to the top of the list.
5. Launch additional instances of `MFCApplication1.exe` and log in with different accounts to test real-time chat.

---

## TCP Protocol Reference (Port `9999`)

Client and Server exchange newline-terminated (`\n`), pipe-delimited (`|`) text packets:

| Action Code | Client Request Format | Purpose |
| :---: | :--- | :--- |
| `1` | `1\|username\|password` | Authenticate user (`ACTION_LOGIN`) |
| `2` | `2\|username\|password` | Register new user (`ACTION_REGISTER`) |
| `3` | `3\|sender\|receiver\|content` | Save and forward a chat message (`ACTION_SEND_MESSAGE`) |
| `4` | `4\|sender\|receiver` | Load conversation history (`ACTION_LOAD_MESSAGE`) |
| `5` | `5\|username` | Retrieve friend list with online status (`ACTION_GET_FRIENDS`) |
| `6` | `6\|username` | Register active client socket and broadcast online status (`ACTION_REGISTER_CLIENT`) |

Server asynchronous notifications:
- `7|ONLINE|username` / `7|OFFLINE|username` — User presence updates
- `NEW_MSG|sender|content|sent_time` — Incoming chat message pushed to recipient
- `OK_SEND|sender|receiver|content|sent_time` — Confirmation of sent message
