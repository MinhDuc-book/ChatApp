#include "pch.h"
#include "TcpChatClient.h"
#include "md5.h"

#include <sstream>

#pragma comment(lib, "ws2_32.lib")

namespace {
constexpr size_t kRecvBufSize = 4096;

void TrimRightCrlf(std::string& s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) {
        s.pop_back();
    }
}
} // namespace

TcpChatClient::TcpChatClient(std::string serverHost, uint16_t serverPort)
    : m_serverHost(std::move(serverHost)), m_serverPort(serverPort) {}

TcpChatClient::~TcpChatClient() {
    Shutdown();
}

void TcpChatClient::SetObserver(ITcpChatObserver* observer) {
    std::lock_guard<std::mutex> lock(m_observerMutex);
    m_observer = observer;
}

bool TcpChatClient::Initialize() {
    if (m_wsaInitialized) {
        return true;
    }
    WSADATA wsaData{};
    const int rs = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (rs != 0) {
        return false;
    }
    m_wsaInitialized = true;
    return true;
}

void TcpChatClient::Shutdown() {
    Disconnect();
    if (m_wsaInitialized) {
        WSACleanup();
        m_wsaInitialized = false;
    }
}

std::string TcpChatClient::GetCurrentUser() const {
    std::lock_guard<std::mutex> lock(m_userMutex);
    return m_currentUser;
}

bool TcpChatClient::IsConnected() const {
    return m_connected.load();
}

void TcpChatClient::NotifyState(ConnectionState state, const std::string& detail) {
    ITcpChatObserver* obs = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_observerMutex);
        obs = m_observer;
    }
    if (obs) {
        obs->OnConnectionStateChanged(state, detail);
    }
}

std::vector<std::string> TcpChatClient::SplitPipe(const std::string& text) {
    std::vector<std::string> parts;
    size_t start = 0;
    while (true) {
        const size_t pos = text.find('|', start);
        if (pos == std::string::npos) {
            parts.push_back(text.substr(start));
            break;
        }
        parts.push_back(text.substr(start, pos - start));
        start = pos + 1;
    }
    return parts;
}

bool TcpChatClient::SendRawPacket(SOCKET sock, const std::string& payload) {
    if (sock == INVALID_SOCKET) {
        return false;
    }
    const std::string packet = payload + "\n";
    int totalSent = 0;
    const int totalLen = static_cast<int>(packet.size());
    while (totalSent < totalLen) {
        const int sent = send(sock, packet.c_str() + totalSent, totalLen - totalSent, 0);
        if (sent == SOCKET_ERROR || sent <= 0) {
            return false;
        }
        totalSent += sent;
    }
    return true;
}

bool TcpChatClient::SendOneShotRequest(const std::string& payload, std::string& outResponse) {
    outResponse.clear();
    if (!Initialize()) {
        outResponse = "FAIL|WSA_INIT_ERROR";
        return false;
    }

    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) {
        outResponse = "FAIL|SOCKET_CREATE_ERROR";
        return false;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(m_serverPort);
    if (inet_pton(AF_INET, m_serverHost.c_str(), &addr.sin_addr) != 1) {
        closesocket(s);
        outResponse = "FAIL|INVALID_SERVER_ADDRESS";
        return false;
    }

    if (connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        closesocket(s);
        outResponse = "FAIL|CANNOT_CONNECT_SERVER";
        return false;
    }

    if (!SendRawPacket(s, payload)) {
        closesocket(s);
        outResponse = "FAIL|SEND_FAILED";
        return false;
    }

    // Wait up to 5 seconds for server reply
    fd_set readSet;
    FD_ZERO(&readSet);
    FD_SET(s, &readSet);
    timeval tv{ 5, 0 };
    const int sel = select(0, &readSet, nullptr, nullptr, &tv);
    if (sel <= 0) {
        closesocket(s);
        outResponse = "FAIL|SERVER_TIMEOUT";
        return false;
    }

    char buf[1024];
    const int bytes = recv(s, buf, static_cast<int>(sizeof(buf)) - 1, 0);
    closesocket(s);

    if (bytes <= 0) {
        outResponse = "FAIL|EMPTY_RESPONSE";
        return false;
    }

    buf[bytes] = '\0';
    outResponse = buf;
    TrimRightCrlf(outResponse);
    return true;
}

bool TcpChatClient::Login(const std::string& username, const std::string& password, std::string& outResponse) {
    // Protocol Action 1: 1|username|md5(password)
    MD5 md5;
    const std::string passHash = md5(password);
    const std::string payload = "1|" + username + "|" + passHash;
    return SendOneShotRequest(payload, outResponse);
}

bool TcpChatClient::Register(const std::string& username, const std::string& password, std::string& outResponse) {
    // Protocol Action 2: 2|username|md5(password)
    MD5 md5;
    const std::string passHash = md5(password);
    const std::string payload = "2|" + username + "|" + passHash;
    return SendOneShotRequest(payload, outResponse);
}

bool TcpChatClient::ConnectSession(const std::string& username, std::string& outError) {
    outError.clear();
    Disconnect();

    if (!Initialize()) {
        outError = "Unable to initialize network connection.";
        NotifyState(ConnectionState::Error, outError);
        return false;
    }

    NotifyState(ConnectionState::Connecting, "Connecting...");

    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) {
        outError = "Unable to create connection.";
        NotifyState(ConnectionState::Error, outError);
        return false;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(m_serverPort);
    if (inet_pton(AF_INET, m_serverHost.c_str(), &addr.sin_addr) != 1) {
        closesocket(s);
        outError = "Invalid server configuration.";
        NotifyState(ConnectionState::Error, outError);
        return false;
    }

    if (connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        closesocket(s);
        outError = "Unable to reach the messaging server.";
        NotifyState(ConnectionState::Error, outError);
        return false;
    }

    HANDLE ev = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    if (ev == nullptr) {
        closesocket(s);
        outError = "Unable to initialize session synchronization.";
        NotifyState(ConnectionState::Error, outError);
        return false;
    }

    {
        std::lock_guard<std::mutex> lock(m_socketMutex);
        m_socket = s;
        m_responseEvent = ev;
    }
    {
        std::lock_guard<std::mutex> lock(m_userMutex);
        m_currentUser = username;
    }

    m_stopping.store(false);
    m_connected.store(true);
    m_receiverThread = std::thread(&TcpChatClient::ReceiverLoop, this);

    // Protocol Action 6: 6|username (register active client socket & broadcast online)
    std::string regResponse;
    if (!SendAndWaitResponse("6|" + username, regResponse) || regResponse.rfind("OK", 0) != 0) {
        Disconnect();
        outError = "Could not start messaging session. Please try again.";
        NotifyState(ConnectionState::Error, outError);
        return false;
    }

    NotifyState(ConnectionState::Connected, "Connected");
    return true;
}

void TcpChatClient::Disconnect() {
    const bool wasConnected = m_connected.exchange(false);
    m_stopping.store(true);

    SOCKET sockToClose = INVALID_SOCKET;
    HANDLE evToSignal = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_socketMutex);
        sockToClose = m_socket;
        m_socket = INVALID_SOCKET;
        evToSignal = m_responseEvent;
    }

    if (sockToClose != INVALID_SOCKET) {
        shutdown(sockToClose, SD_BOTH);
        closesocket(sockToClose);
    }

    if (evToSignal != nullptr) {
        SetEvent(evToSignal);
    }

    if (m_receiverThread.joinable()) {
        if (m_receiverThread.get_id() != std::this_thread::get_id()) {
            m_receiverThread.join();
        } else {
            m_receiverThread.detach();
        }
    }

    {
        std::lock_guard<std::mutex> lock(m_socketMutex);
        if (m_responseEvent != nullptr) {
            CloseHandle(m_responseEvent);
            m_responseEvent = nullptr;
        }
    }

    if (wasConnected) {
        NotifyState(ConnectionState::Disconnected, "Disconnected");
    }
}

bool TcpChatClient::SendAndWaitResponse(const std::string& payload, std::string& outResponse, DWORD timeoutMs) {
    outResponse.clear();
    std::lock_guard<std::mutex> reqLock(m_requestMutex);

    SOCKET sock = INVALID_SOCKET;
    HANDLE ev = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_socketMutex);
        sock = m_socket;
        ev = m_responseEvent;
    }

    if (sock == INVALID_SOCKET || ev == nullptr || !m_connected.load()) {
        return false;
    }

    ResetEvent(ev);
    if (!SendRawPacket(sock, payload)) {
        return false;
    }

    const DWORD dwWait = WaitForSingleObject(ev, timeoutMs);
    if (dwWait != WAIT_OBJECT_0 || m_stopping.load() || !m_connected.load()) {
        return false;
    }

    {
        std::lock_guard<std::mutex> lock(m_responseMutex);
        outResponse = m_lastResponse;
    }
    TrimRightCrlf(outResponse);
    return !outResponse.empty();
}

bool TcpChatClient::GetFriends(std::vector<FriendItem>& outFriends, std::string& outError) {
    outFriends.clear();
    outError.clear();

    const std::string user = GetCurrentUser();
    if (user.empty()) {
        outError = "Please sign in first.";
        return false;
    }

    // Protocol Action 5: 5|currentUser -> OK|count|friend1[+]|friend2[+]|...
    std::string response;
    if (!SendAndWaitResponse("5|" + user, response)) {
        outError = "Unable to load contacts.";
        return false;
    }

    if (response.rfind("OK", 0) != 0) {
        // Server returns FAIL|CANNOT_GET_FRIEND_LIST when no other users exist yet
        if (response.find("CANNOT_GET_FRIEND_LIST") != std::string::npos) {
            return true;
        }
        outError = "Unable to load contacts.";
        return false;
    }

    const auto tokens = SplitPipe(response);
    // tokens[0] = "OK", tokens[1] = count, tokens[2..] = friend entries
    for (size_t i = 2; i < tokens.size(); ++i) {
        std::string entry = tokens[i];
        TrimRightCrlf(entry);
        if (entry.empty()) {
            continue;
        }
        FriendItem item;
        if (entry.back() == '+') {
            item.online = true;
            item.name = entry.substr(0, entry.size() - 1);
        } else {
            item.online = false;
            item.name = entry;
        }
        if (!item.name.empty()) {
            outFriends.push_back(std::move(item));
        }
    }
    return true;
}

bool TcpChatClient::LoadHistory(const std::string& friendName, std::vector<ChatMessage>& outMessages, std::string& outError) {
    outMessages.clear();
    outError.clear();

    const std::string user = GetCurrentUser();
    if (user.empty() || friendName.empty()) {
        outError = "Invalid conversation selected.";
        return false;
    }

    // Protocol Action 4: 4|currentUser|friendName -> OK|count|sender|content|sent_time|...
    std::string response;
    if (!SendAndWaitResponse("4|" + user + "|" + friendName, response)) {
        outError = "Unable to load message history.";
        return false;
    }

    if (response.rfind("OK", 0) != 0) {
        outError = "Unable to load message history.";
        return false;
    }

    const auto tokens = SplitPipe(response);
    for (size_t i = 2; i + 2 < tokens.size(); i += 3) {
        ChatMessage msg;
        msg.sender = tokens[i];
        msg.content = tokens[i + 1];
        msg.sentTime = tokens[i + 2];
        msg.isMe = (msg.sender == user);
        outMessages.push_back(std::move(msg));
    }
    return true;
}

bool TcpChatClient::SendChatMessage(const std::string& receiver, const std::string& content, std::string& outError) {
    outError.clear();

    const std::string user = GetCurrentUser();
    if (user.empty()) {
        outError = "Please sign in first.";
        return false;
    }

    SOCKET sock = INVALID_SOCKET;
    {
        std::lock_guard<std::mutex> lock(m_socketMutex);
        sock = m_socket;
    }

    if (sock == INVALID_SOCKET || !m_connected.load()) {
        outError = "You are offline. Click Reconnect to send messages.";
        return false;
    }

    // Protocol Action 3: 3|sender|receiver|content (async; server responds with OK_SEND|...)
    const std::string payload = "3|" + user + "|" + receiver + "|" + content;
    std::lock_guard<std::mutex> reqLock(m_requestMutex);
    if (!SendRawPacket(sock, payload)) {
        outError = "Failed to send message. Please try again.";
        return false;
    }
    return true;
}

void TcpChatClient::ReceiverLoop() {
    char buf[kRecvBufSize];
    std::string accumulated;
    bool droppedUnexpectedly = false;

    while (!m_stopping.load()) {
        SOCKET sock = INVALID_SOCKET;
        {
            std::lock_guard<std::mutex> lock(m_socketMutex);
            sock = m_socket;
        }
        if (sock == INVALID_SOCKET) {
            break;
        }

        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET(sock, &readSet);
        timeval tv{ 1, 0 };

        const int sel = select(0, &readSet, nullptr, nullptr, &tv);
        if (sel == SOCKET_ERROR) {
            droppedUnexpectedly = !m_stopping.load();
            break;
        }
        if (sel == 0) {
            continue;
        }

        const int bytes = recv(sock, buf, static_cast<int>(sizeof(buf)) - 1, 0);
        if (bytes <= 0) {
            droppedUnexpectedly = !m_stopping.load();
            break;
        }

        buf[bytes] = '\0';
        accumulated.append(buf, bytes);

        size_t pos = 0;
        while ((pos = accumulated.find('\n')) != std::string::npos) {
            std::string line = accumulated.substr(0, pos);
            accumulated.erase(0, pos + 1);
            TrimRightCrlf(line);
            if (!line.empty()) {
                DispatchServerLine(line);
            }
        }
    }

    if (droppedUnexpectedly) {
        m_connected.store(false);
        HANDLE ev = nullptr;
        {
            std::lock_guard<std::mutex> lock(m_socketMutex);
            if (m_socket != INVALID_SOCKET) {
                closesocket(m_socket);
                m_socket = INVALID_SOCKET;
            }
            ev = m_responseEvent;
        }
        if (ev != nullptr) {
            SetEvent(ev);
        }
        NotifyState(ConnectionState::Error, "Connection lost.");
    }
}

void TcpChatClient::DispatchServerLine(const std::string& line) {
    ITcpChatObserver* obs = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_observerMutex);
        obs = m_observer;
    }

    // Async push: NEW_MSG|sender|content|sent_time
    if (line.rfind("NEW_MSG|", 0) == 0) {
        const auto parts = SplitPipe(line);
        if (parts.size() >= 4 && obs) {
            obs->OnIncomingMessage(parts[1], parts[2], parts[3]);
        }
        return;
    }

    // Async push: 7|ONLINE|username or 7|OFFLINE|username
    if (line.rfind("7|", 0) == 0) {
        const auto parts = SplitPipe(line);
        if (parts.size() >= 3 && obs) {
            const bool isOnline = (parts[1] == "ONLINE");
            obs->OnPresenceChanged(parts[2], isOnline);
        }
        return;
    }

    // Async push: OK_SEND|sender|receiver|content|sent_time
    if (line.rfind("OK_SEND|", 0) == 0) {
        const auto parts = SplitPipe(line);
        if (parts.size() >= 5 && obs) {
            obs->OnMessageSentAck(parts[1], parts[2], parts[3], parts[4]);
        }
        return;
    }

    // Synchronous request reply: OK|..., FAIL|...
    HANDLE ev = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_responseMutex);
        m_lastResponse = line;
    }
    {
        std::lock_guard<std::mutex> lock(m_socketMutex);
        ev = m_responseEvent;
    }
    if (ev != nullptr) {
        SetEvent(ev);
    }
}
