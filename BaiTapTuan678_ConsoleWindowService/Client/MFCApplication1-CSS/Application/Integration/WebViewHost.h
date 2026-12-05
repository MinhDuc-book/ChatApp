#pragma once

#include <functional>
#include <string>
#include <wrl.h>
#include <WebView2.h>

class WebViewHost {
public:
    using MessageCallback = std::function<void(const std::string& jsonUtf8)>;
    using ReadyCallback = std::function<void(bool ok, const std::wstring& errorMessage)>;

    WebViewHost() = default;
    ~WebViewHost();

    WebViewHost(const WebViewHost&) = delete;
    WebViewHost& operator=(const WebViewHost&) = delete;

    bool Initialize(HWND parentHwnd, MessageCallback onMessage, ReadyCallback onReady);
    void Resize(const RECT& bounds);
    void PostJsonMessage(const std::wstring& jsonMessage);
    void Shutdown();

    bool IsReady() const { return m_webview != nullptr; }

private:
    static std::wstring ResolveWebUiDirectory();
    static std::wstring ResolveUserDataDirectory();

private:
    HWND m_parentHwnd = nullptr;
    MessageCallback m_onMessage;
    ReadyCallback m_onReady;

    Microsoft::WRL::ComPtr<ICoreWebView2Environment> m_environment;
    Microsoft::WRL::ComPtr<ICoreWebView2Controller> m_controller;
    Microsoft::WRL::ComPtr<ICoreWebView2> m_webview;
    EventRegistrationToken m_webMessageToken{};
    EventRegistrationToken m_navigationStartingToken{};
    bool m_hasWebMessageToken = false;
    bool m_hasNavigationToken = false;
};
