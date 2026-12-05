#include "pch.h"
#include "WebBridge.h"
#include "JsonUtil.h"

#include <sstream>

namespace {

std::string TrimWhitespace(const std::string& input) {
    size_t start = 0;
    while (start < input.size() && (input[start] == ' ' || input[start] == '\t' || input[start] == '\r' || input[start] == '\n')) {
        ++start;
    }
    size_t end = input.size();
    while (end > start && (input[end - 1] == ' ' || input[end - 1] == '\t' || input[end - 1] == '\r' || input[end - 1] == '\n')) {
        --end;
    }
    return input.substr(start, end - start);
}

} // namespace

WebBridge::WebBridge(HWND hostHwnd, TcpChatClient& tcpClient)
    : m_hostHwnd(hostHwnd), m_tcp(tcpClient) {
    m_tcp.SetObserver(this);
    m_workerThread = std::thread(&WebBridge::WorkerLoop, this);
}

WebBridge::~WebBridge() {
    Shutdown();
}

void WebBridge::Shutdown() {
    if (m_shutdown.exchange(true)) {
        return;
    }
    m_tcp.SetObserver(nullptr);
    {
        std::lock_guard<std::mutex> lock(m_queueMutex);
        while (!m_tasks.empty()) {
            m_tasks.pop();
        }
    }
    m_queueCv.notify_all();
    if (m_workerThread.joinable()) {
        m_workerThread.join();
    }
    m_hostHwnd = nullptr;
}

void WebBridge::EnqueueTask(std::function<void()> task) {
    if (m_shutdown.load()) {
        return;
    }
    {
        std::lock_guard<std::mutex> lock(m_queueMutex);
        m_tasks.push(std::move(task));
    }
    m_queueCv.notify_one();
}

void WebBridge::WorkerLoop() {
    while (true) {
        std::function<void()> task;
        {
            std::unique_lock<std::mutex> lock(m_queueMutex);
            m_queueCv.wait(lock, [this]() { return m_shutdown.load() || !m_tasks.empty(); });
            if (m_shutdown.load()) {
                break;
            }
            task = std::move(m_tasks.front());
            m_tasks.pop();
        }
        if (task) {
            task();
        }
    }
}

void WebBridge::PostJsonToUi(const std::string& jsonUtf8) {
    if (m_shutdown.load() || m_hostHwnd == nullptr || !::IsWindow(m_hostHwnd)) {
        return;
    }
    auto* payload = new std::wstring(JsonUtil::Utf8ToWide(jsonUtf8));
    if (!::PostMessageW(m_hostHwnd, WM_APP_WEB_EVENT, 0, reinterpret_cast<LPARAM>(payload))) {
        delete payload;
    }
}

bool WebBridge::HasProtocolForbiddenChars(const std::string& value) {
    for (char c : value) {
        if (c == '|' || c == '\r' || c == '\n') {
            return true;
        }
    }
    return false;
}

std::string WebBridge::ConnectionStateToString(ConnectionState state) {
    switch (state) {
    case ConnectionState::Disconnected: return "disconnected";
    case ConnectionState::Connecting:   return "connecting";
    case ConnectionState::Connected:    return "connected";
    case ConnectionState::Error:        return "error";
    default:                            return "disconnected";
    }
}

void WebBridge::HandleWebMessage(const std::string& jsonUtf8) {
    if (m_shutdown.load()) {
        return;
    }

    std::unordered_map<std::string, std::string> fields;
    if (!JsonUtil::ParseFlatObject(jsonUtf8, fields)) {
        EmitError("bridge", "Invalid request format.");
        return;
    }

    const std::string action = JsonUtil::GetString(fields, "action");
    if (action == "ready") {
        const std::string stateStr = m_tcp.IsConnected() ? "connected" : "disconnected";
        std::ostringstream oss;
        oss << "{\"type\":\"init\",\"status\":" << JsonUtil::Quote(stateStr) << "}";
        PostJsonToUi(oss.str());
        return;
    }

    if (action == "login") {
        const std::string username = TrimWhitespace(JsonUtil::GetString(fields, "username"));
        const std::string password = JsonUtil::GetString(fields, "password");
        EnqueueTask([this, username, password]() { HandleLogin(username, password); });
        return;
    }

    if (action == "register") {
        const std::string username = TrimWhitespace(JsonUtil::GetString(fields, "username"));
        const std::string password = JsonUtil::GetString(fields, "password");
        const std::string verifyPassword = JsonUtil::GetString(fields, "verifyPassword");
        EnqueueTask([this, username, password, verifyPassword]() {
            HandleRegister(username, password, verifyPassword);
        });
        return;
    }

    if (action == "connect") {
        EnqueueTask([this]() { HandleConnectSession(); });
        return;
    }

    if (action == "disconnect") {
        EnqueueTask([this]() { HandleDisconnect(); });
        return;
    }

    if (action == "logout") {
        EnqueueTask([this]() { HandleLogout(); });
        return;
    }

    if (action == "getFriends") {
        EnqueueTask([this]() { HandleGetFriends(); });
        return;
    }

    if (action == "loadMessages") {
        const std::string friendName = TrimWhitespace(JsonUtil::GetString(fields, "friendName"));
        EnqueueTask([this, friendName]() { HandleLoadMessages(friendName); });
        return;
    }

    if (action == "sendMessage") {
        const std::string receiver = TrimWhitespace(JsonUtil::GetString(fields, "receiver"));
        const std::string content = TrimWhitespace(JsonUtil::GetString(fields, "content"));
        EnqueueTask([this, receiver, content]() { HandleSendMessage(receiver, content); });
        return;
    }

    EmitError("bridge", "Unsupported action.");
}

void WebBridge::HandleLogin(const std::string& username, const std::string& password) {
    if (username.empty() || password.empty()) {
        EmitAuthResult("login", false, "", "Please enter your username and password.");
        return;
    }
    if (HasProtocolForbiddenChars(username) || HasProtocolForbiddenChars(password)) {
        EmitAuthResult("login", false, "", "Username and password cannot contain '|' or line breaks.");
        return;
    }

    std::string response;
    if (!m_tcp.Login(username, password, response)) {
        EmitAuthResult("login", false, "", "Unable to reach the messaging server. Please try again later.");
        return;
    }

    if (response.rfind("OK", 0) != 0) {
        EmitAuthResult("login", false, "", "Invalid username or password.");
        return;
    }

    {
        std::lock_guard<std::mutex> lock(m_authMutex);
        m_authenticatedUser = username;
    }

    std::string connectErr;
    if (!m_tcp.ConnectSession(username, connectErr)) {
        EmitAuthResult("login", false, "", connectErr);
        return;
    }

    EmitAuthResult("login", true, username, "Signed in successfully.");

    std::vector<FriendItem> friends;
    std::string friendErr;
    if (m_tcp.GetFriends(friends, friendErr)) {
        EmitFriendsList(username, friends);
    } else if (!friendErr.empty()) {
        EmitError("friends", friendErr);
    }
}

void WebBridge::HandleRegister(const std::string& username, const std::string& password, const std::string& verifyPassword) {
    if (username.empty() || password.empty() || verifyPassword.empty()) {
        EmitAuthResult("register", false, "", "Please fill in all fields.");
        return;
    }
    if (password != verifyPassword) {
        EmitAuthResult("register", false, "", "Passwords do not match.");
        return;
    }
    if (HasProtocolForbiddenChars(username) || HasProtocolForbiddenChars(password)) {
        EmitAuthResult("register", false, "", "Username and password cannot contain '|' or line breaks.");
        return;
    }

    std::string response;
    if (!m_tcp.Register(username, password, response)) {
        EmitAuthResult("register", false, "", "Unable to reach the messaging server. Please try again later.");
        return;
    }

    if (response.rfind("OK", 0) == 0) {
        EmitAuthResult("register", true, username, "Account created! You can sign in now.");
    } else if (response.find("EXISTED") != std::string::npos) {
        EmitAuthResult("register", false, "", "That username is already taken.");
    } else {
        EmitAuthResult("register", false, "", "Unable to create account. Please try again.");
    }
}

void WebBridge::HandleConnectSession() {
    std::string user;
    {
        std::lock_guard<std::mutex> lock(m_authMutex);
        user = m_authenticatedUser;
    }
    if (user.empty()) {
        EmitError("connection", "Please sign in first.");
        return;
    }

    std::string connectErr;
    if (!m_tcp.ConnectSession(user, connectErr)) {
        EmitError("connection", connectErr);
        return;
    }

    std::vector<FriendItem> friends;
    std::string friendErr;
    if (m_tcp.GetFriends(friends, friendErr)) {
        EmitFriendsList(user, friends);
    }
}

void WebBridge::HandleDisconnect() {
    m_tcp.Disconnect();
}

void WebBridge::HandleLogout() {
    m_tcp.Disconnect();
    {
        std::lock_guard<std::mutex> lock(m_authMutex);
        m_authenticatedUser.clear();
    }
    PostJsonToUi("{\"type\":\"loggedOut\"}");
}

void WebBridge::HandleGetFriends() {
    std::string user;
    {
        std::lock_guard<std::mutex> lock(m_authMutex);
        user = m_authenticatedUser;
    }
    std::vector<FriendItem> friends;
    std::string err;
    if (m_tcp.GetFriends(friends, err)) {
        EmitFriendsList(user, friends);
    } else {
        EmitError("friends", err);
    }
}

void WebBridge::HandleLoadMessages(const std::string& friendName) {
    if (friendName.empty() || HasProtocolForbiddenChars(friendName)) {
        EmitError("history", "Invalid contact.");
        return;
    }
    std::vector<ChatMessage> messages;
    std::string err;
    if (m_tcp.LoadHistory(friendName, messages, err)) {
        EmitChatHistory(friendName, messages);
    } else {
        EmitError("history", err);
    }
}

void WebBridge::HandleSendMessage(const std::string& receiver, const std::string& content) {
    if (receiver.empty()) {
        EmitError("send", "Please select a contact first.");
        return;
    }
    if (content.empty()) {
        return;
    }
    if (HasProtocolForbiddenChars(receiver) || HasProtocolForbiddenChars(content)) {
        EmitError("send", "Messages cannot contain '|' or line breaks.");
        return;
    }

    std::string err;
    if (!m_tcp.SendChatMessage(receiver, content, err)) {
        EmitError("send", err);
    }
}

void WebBridge::EmitAuthResult(const std::string& mode, bool ok, const std::string& username, const std::string& message) {
    std::ostringstream oss;
    oss << "{\"type\":\"authResult\""
        << ",\"mode\":" << JsonUtil::Quote(mode)
        << ",\"ok\":" << (ok ? "true" : "false")
        << ",\"username\":" << JsonUtil::Quote(username)
        << ",\"message\":" << JsonUtil::Quote(message)
        << "}";
    PostJsonToUi(oss.str());
}

void WebBridge::EmitFriendsList(const std::string& currentUser, const std::vector<FriendItem>& friends) {
    std::ostringstream oss;
    oss << "{\"type\":\"friendsList\""
        << ",\"currentUser\":" << JsonUtil::Quote(currentUser)
        << ",\"friends\":[";
    for (size_t i = 0; i < friends.size(); ++i) {
        if (i > 0) oss << ',';
        oss << "{\"name\":" << JsonUtil::Quote(friends[i].name)
            << ",\"online\":" << (friends[i].online ? "true" : "false")
            << "}";
    }
    oss << "]}";
    PostJsonToUi(oss.str());
}

void WebBridge::EmitChatHistory(const std::string& friendName, const std::vector<ChatMessage>& messages) {
    std::ostringstream oss;
    oss << "{\"type\":\"chatHistory\""
        << ",\"friendName\":" << JsonUtil::Quote(friendName)
        << ",\"messages\":[";
    for (size_t i = 0; i < messages.size(); ++i) {
        if (i > 0) oss << ',';
        oss << "{\"sender\":" << JsonUtil::Quote(messages[i].sender)
            << ",\"content\":" << JsonUtil::Quote(messages[i].content)
            << ",\"sentTime\":" << JsonUtil::Quote(messages[i].sentTime)
            << ",\"isMe\":" << (messages[i].isMe ? "true" : "false")
            << "}";
    }
    oss << "]}";
    PostJsonToUi(oss.str());
}

void WebBridge::EmitError(const std::string& context, const std::string& message) {
    std::ostringstream oss;
    oss << "{\"type\":\"error\""
        << ",\"context\":" << JsonUtil::Quote(context)
        << ",\"message\":" << JsonUtil::Quote(message)
        << "}";
    PostJsonToUi(oss.str());
}

void WebBridge::OnConnectionStateChanged(ConnectionState state, const std::string& detail) {
    std::ostringstream oss;
    oss << "{\"type\":\"connectionStatus\""
        << ",\"status\":" << JsonUtil::Quote(ConnectionStateToString(state))
        << ",\"detail\":" << JsonUtil::Quote(detail)
        << "}";
    PostJsonToUi(oss.str());
}

void WebBridge::OnIncomingMessage(const std::string& sender, const std::string& content, const std::string& sentTime) {
    std::ostringstream oss;
    oss << "{\"type\":\"messageReceived\""
        << ",\"sender\":" << JsonUtil::Quote(sender)
        << ",\"content\":" << JsonUtil::Quote(content)
        << ",\"sentTime\":" << JsonUtil::Quote(sentTime)
        << "}";
    PostJsonToUi(oss.str());
}

void WebBridge::OnMessageSentAck(const std::string& sender, const std::string& receiver, const std::string& content, const std::string& sentTime) {
    std::ostringstream oss;
    oss << "{\"type\":\"messageSent\""
        << ",\"sender\":" << JsonUtil::Quote(sender)
        << ",\"receiver\":" << JsonUtil::Quote(receiver)
        << ",\"content\":" << JsonUtil::Quote(content)
        << ",\"sentTime\":" << JsonUtil::Quote(sentTime)
        << "}";
    PostJsonToUi(oss.str());
}

void WebBridge::OnPresenceChanged(const std::string& username, bool online) {
    std::ostringstream oss;
    oss << "{\"type\":\"presenceChanged\""
        << ",\"username\":" << JsonUtil::Quote(username)
        << ",\"online\":" << (online ? "true" : "false")
        << "}";
    PostJsonToUi(oss.str());
}

void WebBridge::OnProtocolError(const std::string& context, const std::string& message) {
    EmitError(context, message);
}
