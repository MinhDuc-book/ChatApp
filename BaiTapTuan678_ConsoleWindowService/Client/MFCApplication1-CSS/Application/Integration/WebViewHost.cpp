#include "pch.h"
#include "WebViewHost.h"
#include "JsonUtil.h"

#include <shlobj.h>
#include <filesystem>

using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;

namespace {
constexpr wchar_t kVirtualHostName[] = L"appassets.local";
constexpr wchar_t kAllowedOriginPrefix[] = L"https://appassets.local/";
} // namespace

WebViewHost::~WebViewHost() {
    Shutdown();
}

std::wstring WebViewHost::ResolveWebUiDirectory() {
    wchar_t exePath[MAX_PATH]{};
    if (GetModuleFileNameW(nullptr, exePath, MAX_PATH) == 0) {
        return {};
    }
    const std::filesystem::path exeDir = std::filesystem::path(exePath).parent_path();

    // Primary: deployed beside executable (<OutDir>\WebUI)
    const std::filesystem::path deployed = exeDir / L"WebUI";
    if (std::filesystem::exists(deployed / L"index.html")) {
        return deployed.wstring();
    }

    // Fallback when launched directly inside project tree (e.g. x64\Debug\ -> ..\..\Application\WebUI)
    const std::filesystem::path devRelative = exeDir.parent_path().parent_path() / L"Application" / L"WebUI";
    if (std::filesystem::exists(devRelative / L"index.html")) {
        return std::filesystem::weakly_canonical(devRelative).wstring();
    }

    return deployed.wstring();
}

std::wstring WebViewHost::ResolveUserDataDirectory() {
    PWSTR localAppData = nullptr;
    std::filesystem::path baseDir;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &localAppData)) && localAppData != nullptr) {
        baseDir = std::filesystem::path(localAppData) / L"MFCApplication1-CSS" / L"WebView2";
        CoTaskMemFree(localAppData);
    } else {
        wchar_t tempPath[MAX_PATH]{};
        GetTempPathW(MAX_PATH, tempPath);
        baseDir = std::filesystem::path(tempPath) / L"MFCApplication1-CSS-WebView2";
    }
    std::error_code ec;
    std::filesystem::create_directories(baseDir, ec);
    return baseDir.wstring();
}

bool WebViewHost::Initialize(HWND parentHwnd, MessageCallback onMessage, ReadyCallback onReady) {
    m_parentHwnd = parentHwnd;
    m_onMessage = std::move(onMessage);
    m_onReady = std::move(onReady);

    const std::wstring webUiDir = ResolveWebUiDirectory();
    if (!std::filesystem::exists(std::filesystem::path(webUiDir) / L"index.html")) {
        if (m_onReady) {
            m_onReady(false, L"Application UI files could not be found.");
        }
        return false;
    }

    const std::wstring userDataDir = ResolveUserDataDirectory();

    const HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(
        nullptr,
        userDataDir.c_str(),
        nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [this, webUiDir](HRESULT envResult, ICoreWebView2Environment* env) -> HRESULT {
                if (FAILED(envResult) || env == nullptr) {
                    if (m_onReady) {
                        m_onReady(false, L"Failed to initialize Microsoft Edge WebView2 Runtime.");
                    }
                    return envResult;
                }

                m_environment = env;
                return env->CreateCoreWebView2Controller(
                    m_parentHwnd,
                    Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                        [this, webUiDir](HRESULT ctrlResult, ICoreWebView2Controller* controller) -> HRESULT {
                            if (FAILED(ctrlResult) || controller == nullptr) {
                                if (m_onReady) {
                                    m_onReady(false, L"Failed to create application view.");
                                }
                                return ctrlResult;
                            }

                            m_controller = controller;
                            m_controller->get_CoreWebView2(&m_webview);
                            if (!m_webview) {
                                if (m_onReady) {
                                    m_onReady(false, L"Failed to initialize application view.");
                                }
                                return E_FAIL;
                            }

                            // Configure WebView2 settings safely
                            ComPtr<ICoreWebView2Settings> settings;
                            if (SUCCEEDED(m_webview->get_Settings(&settings)) && settings) {
                                settings->put_IsScriptEnabled(TRUE);
                                settings->put_IsWebMessageEnabled(TRUE);
                                settings->put_AreDefaultScriptDialogsEnabled(FALSE);
                                settings->put_IsStatusBarEnabled(FALSE);
#ifdef _DEBUG
                                settings->put_AreDevToolsEnabled(TRUE);
#else
                                settings->put_AreDevToolsEnabled(FALSE);
#endif
                            }

                            // Map controlled virtual origin https://appassets.local/ -> local WebUI folder
                            ComPtr<ICoreWebView2_3> webview3;
                            if (SUCCEEDED(m_webview.As(&webview3)) && webview3) {
                                webview3->SetVirtualHostNameToFolderMapping(
                                    kVirtualHostName,
                                    webUiDir.c_str(),
                                    COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_ALLOW);
                            }

                            // Restrict navigation strictly to our local virtual origin
                            if (SUCCEEDED(m_webview->add_NavigationStarting(
                                    Callback<ICoreWebView2NavigationStartingEventHandler>(
                                        [](ICoreWebView2*, ICoreWebView2NavigationStartingEventArgs* args) -> HRESULT {
                                            LPWSTR uriRaw = nullptr;
                                            if (SUCCEEDED(args->get_Uri(&uriRaw)) && uriRaw != nullptr) {
                                                const std::wstring uri(uriRaw);
                                                CoTaskMemFree(uriRaw);
                                                if (uri.rfind(kAllowedOriginPrefix, 0) != 0) {
                                                    args->put_Cancel(TRUE);
                                                }
                                            }
                                            return S_OK;
                                        })
                                        .Get(),
                                    &m_navigationStartingToken))) {
                                m_hasNavigationToken = true;
                            }

                            // Register JS -> C++ message listener
                            if (SUCCEEDED(m_webview->add_WebMessageReceived(
                                    Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                                        [this](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) -> HRESULT {
                                            LPWSTR msgRaw = nullptr;
                                            if (SUCCEEDED(args->get_WebMessageAsJson(&msgRaw)) && msgRaw != nullptr) {
                                                const std::wstring wideJson(msgRaw);
                                                CoTaskMemFree(msgRaw);
                                                if (m_onMessage) {
                                                    m_onMessage(JsonUtil::WideToUtf8(wideJson));
                                                }
                                            }
                                            return S_OK;
                                        })
                                        .Get(),
                                    &m_webMessageToken))) {
                                m_hasWebMessageToken = true;
                            }

                            RECT bounds{};
                            GetClientRect(m_parentHwnd, &bounds);
                            Resize(bounds);
                            m_controller->put_IsVisible(TRUE);

                            m_webview->Navigate(L"https://appassets.local/index.html");

                            if (m_onReady) {
                                m_onReady(true, L"");
                            }
                            return S_OK;
                        })
                        .Get());
            })
            .Get());

    if (FAILED(hr) && m_onReady) {
        m_onReady(false, L"Failed to start WebView2 runtime.");
        return false;
    }
    return SUCCEEDED(hr);
}

void WebViewHost::Resize(const RECT& bounds) {
    if (m_controller) {
        m_controller->put_Bounds(bounds);
    }
}

void WebViewHost::PostJsonMessage(const std::wstring& jsonMessage) {
    if (m_webview) {
        m_webview->PostWebMessageAsJson(jsonMessage.c_str());
    }
}

void WebViewHost::Shutdown() {
    if (m_webview) {
        if (m_hasWebMessageToken) {
            m_webview->remove_WebMessageReceived(m_webMessageToken);
            m_hasWebMessageToken = false;
        }
        if (m_hasNavigationToken) {
            m_webview->remove_NavigationStarting(m_navigationStartingToken);
            m_hasNavigationToken = false;
        }
        m_webview.Reset();
    }
    if (m_controller) {
        m_controller->Close();
        m_controller.Reset();
    }
    m_environment.Reset();
    m_parentHwnd = nullptr;
}
