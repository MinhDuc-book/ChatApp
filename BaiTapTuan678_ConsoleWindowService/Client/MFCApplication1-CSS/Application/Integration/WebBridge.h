#pragma once

#include "../Native/TcpChatClient.h"

#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <queue>
#include <string>
#include <thread>

#define WM_APP_WEB_EVENT (WM_APP + 101)

class WebBridge : public ITcpChatObserver {
public:
    WebBridge(HWND hostHwnd, TcpChatClient& tcpClient);
    ~WebBridge() override;

    WebBridge(const WebBridge&) = delete;
    WebBridge& operator=(const WebBridge&) = delete;

    void Shutdown();

    // Invoked on UI thread when JavaScript calls window.chrome.webview.postMessage(...)
    void HandleWebMessage(const std::string& jsonUtf8);

    // ITcpChatObserver overrides (may be called from TCP worker threads)
    void OnConnectionStateChanged(ConnectionState state, const std::string& detail) override;
    void OnIncomingMessage(const std::string& sender, const std::string& content, const std::string& sentTime) override;
    void OnMessageSentAck(const std::string& sender, const std::string& receiver, const std::string& content, const std::string& sentTime) override;
    void OnPresenceChanged(const std::string& username, bool online) override;
    void OnProtocolError(const std::string& context, const std::string& message) override;

private:
    void EnqueueTask(std::function<void()> task);
    void WorkerLoop();
    void PostJsonToUi(const std::string& jsonUtf8);

    static bool HasProtocolForbiddenChars(const std::string& value);
    static std::string ConnectionStateToString(ConnectionState state);

    void HandleLogin(const std::string& username, const std::string& password);
    void HandleRegister(const std::string& username, const std::string& password, const std::string& verifyPassword);
    void HandleConnectSession();
    void HandleDisconnect();
    void HandleLogout();
    void HandleGetFriends();
    void HandleLoadMessages(const std::string& friendName);
    void HandleSendMessage(const std::string& receiver, const std::string& content);

    void EmitAuthResult(const std::string& mode, bool ok, const std::string& username, const std::string& message);
    void EmitFriendsList(const std::string& currentUser, const std::vector<FriendItem>& friends);
    void EmitChatHistory(const std::string& friendName, const std::vector<ChatMessage>& messages);
    void EmitError(const std::string& context, const std::string& message);

private:
    HWND m_hostHwnd = nullptr;
    TcpChatClient& m_tcp;

    std::atomic<bool> m_shutdown{ false };
    std::mutex m_queueMutex;
    std::condition_variable m_queueCv;
    std::queue<std::function<void()>> m_tasks;
    std::thread m_workerThread;

    std::mutex m_authMutex;
    std::string m_authenticatedUser;
};
