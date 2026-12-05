#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

struct FriendItem {
    std::string name;
    bool online = false;
};

struct ChatMessage {
    std::string sender;
    std::string content;
    std::string sentTime;
    bool isMe = false;
};

enum class ConnectionState {
    Disconnected,
    Connecting,
    Connected,
    Error
};

class ITcpChatObserver {
public:
    virtual ~ITcpChatObserver() = default;
    virtual void OnConnectionStateChanged(ConnectionState state, const std::string& detail) = 0;
    virtual void OnIncomingMessage(const std::string& sender, const std::string& content, const std::string& sentTime) = 0;
    virtual void OnMessageSentAck(const std::string& sender, const std::string& receiver, const std::string& content, const std::string& sentTime) = 0;
    virtual void OnPresenceChanged(const std::string& username, bool online) = 0;
    virtual void OnProtocolError(const std::string& context, const std::string& message) = 0;
};

class TcpChatClient {
public:
    explicit TcpChatClient(std::string serverHost = "127.0.0.1", uint16_t serverPort = 9999);
    ~TcpChatClient();

    TcpChatClient(const TcpChatClient&) = delete;
    TcpChatClient& operator=(const TcpChatClient&) = delete;

    void SetObserver(ITcpChatObserver* observer);

    bool Initialize();
    void Shutdown();

    // Short-lived auth requests (matching CLoginDlg / CSigninDlg protocol)
    bool Login(const std::string& username, const std::string& password, std::string& outResponse);
    bool Register(const std::string& username, const std::string& password, std::string& outResponse);

    // Persistent session operations (matching CMFCApplication1Dlg protocol)
    bool ConnectSession(const std::string& username, std::string& outError);
    void Disconnect();
    bool IsConnected() const;

    bool GetFriends(std::vector<FriendItem>& outFriends, std::string& outError);
    bool LoadHistory(const std::string& friendName, std::vector<ChatMessage>& outMessages, std::string& outError);
    bool SendChatMessage(const std::string& receiver, const std::string& content, std::string& outError);

    std::string GetCurrentUser() const;
    std::string GetServerHost() const { return m_serverHost; }
    uint16_t GetServerPort() const { return m_serverPort; }

private:
    bool SendOneShotRequest(const std::string& payload, std::string& outResponse);
    bool SendAndWaitResponse(const std::string& payload, std::string& outResponse, DWORD timeoutMs = 5000);
    bool SendRawPacket(SOCKET sock, const std::string& payload);
    void ReceiverLoop();
    void DispatchServerLine(const std::string& line);
    void NotifyState(ConnectionState state, const std::string& detail);
    static std::vector<std::string> SplitPipe(const std::string& text);

private:
    std::string m_serverHost;
    uint16_t m_serverPort;

    bool m_wsaInitialized = false;
    ITcpChatObserver* m_observer = nullptr;
    mutable std::mutex m_observerMutex;

    SOCKET m_socket = INVALID_SOCKET;
    HANDLE m_responseEvent = nullptr;
    std::thread m_receiverThread;
    std::atomic<bool> m_stopping{ false };
    std::atomic<bool> m_connected{ false };

    std::mutex m_socketMutex;
    std::mutex m_requestMutex;
    std::mutex m_responseMutex;
    std::string m_lastResponse;

    mutable std::mutex m_userMutex;
    std::string m_currentUser;
};
