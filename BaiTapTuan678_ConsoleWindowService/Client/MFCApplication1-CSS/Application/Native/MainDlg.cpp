#include "pch.h"
#include "ChatApp.h"
#include "MainDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace {
constexpr int kDefaultWindowWidth = 1120;
constexpr int kDefaultWindowHeight = 740;
constexpr int kMinWindowWidth = 760;
constexpr int kMinWindowHeight = 540;
} // namespace

CMainDlg::CMainDlg(CWnd* pParent)
    : CDialogEx(IDD_MAIN_DIALOG, pParent),
      m_tcpClient("127.0.0.1", 9999) {
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CMainDlg::DoDataExchange(CDataExchange* pDX) {
    CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CMainDlg, CDialogEx)
    ON_WM_PAINT()
    ON_WM_QUERYDRAGICON()
    ON_WM_SIZE()
    ON_WM_GETMINMAXINFO()
    ON_WM_DESTROY()
    ON_MESSAGE(WM_APP_WEB_EVENT, &CMainDlg::OnWebEvent)
END_MESSAGE_MAP()

BOOL CMainDlg::OnInitDialog() {
    CDialogEx::OnInitDialog();

    SetIcon(m_hIcon, TRUE);
    SetIcon(m_hIcon, FALSE);
    SetWindowText(_T("Chat"));
    SetWindowPos(nullptr, 0, 0, kDefaultWindowWidth, kDefaultWindowHeight, SWP_NOMOVE | SWP_NOZORDER);
    CenterWindow();

    if (!m_tcpClient.Initialize()) {
        AfxMessageBox(_T("Failed to initialize networking."));
        EndDialog(IDCANCEL);
        return FALSE;
    }

    m_bridge = std::make_unique<WebBridge>(m_hWnd, m_tcpClient);

    m_webViewHost.Initialize(
        m_hWnd,
        [this](const std::string& jsonUtf8) {
            if (m_bridge) {
                m_bridge->HandleWebMessage(jsonUtf8);
            }
        },
        [this](bool ok, const std::wstring& errorMessage) {
            if (!ok) {
                AfxMessageBox(errorMessage.c_str(), MB_ICONERROR | MB_OK);
            }
        });

    return TRUE;
}

BOOL CMainDlg::PreTranslateMessage(MSG* pMsg) {
    // Allow Enter/Escape to be handled inside WebView2 instead of closing the MFC dialog
    if (pMsg->message == WM_KEYDOWN && (pMsg->wParam == VK_RETURN || pMsg->wParam == VK_ESCAPE)) {
        return FALSE;
    }
    return CDialogEx::PreTranslateMessage(pMsg);
}

void CMainDlg::OnPaint() {
    if (IsIconic()) {
        CPaintDC dc(this);
        SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

        const int cxIcon = GetSystemMetrics(SM_CXICON);
        const int cyIcon = GetSystemMetrics(SM_CYICON);
        CRect rect;
        GetClientRect(&rect);
        const int x = (rect.Width() - cxIcon + 1) / 2;
        const int y = (rect.Height() - cyIcon + 1) / 2;
        dc.DrawIcon(x, y, m_hIcon);
    } else {
        CDialogEx::OnPaint();
    }
}

HCURSOR CMainDlg::OnQueryDragIcon() {
    return static_cast<HCURSOR>(m_hIcon);
}

void CMainDlg::OnSize(UINT nType, int cx, int cy) {
    CDialogEx::OnSize(nType, cx, cy);
    if (nType != SIZE_MINIMIZED && m_webViewHost.IsReady()) {
        RECT bounds{ 0, 0, cx, cy };
        m_webViewHost.Resize(bounds);
    }
}

void CMainDlg::OnGetMinMaxInfo(MINMAXINFO* lpMMI) {
    CDialogEx::OnGetMinMaxInfo(lpMMI);
    lpMMI->ptMinTrackSize.x = kMinWindowWidth;
    lpMMI->ptMinTrackSize.y = kMinWindowHeight;
}

LRESULT CMainDlg::OnWebEvent(WPARAM, LPARAM lParam) {
    std::unique_ptr<std::wstring> jsonPayload(reinterpret_cast<std::wstring*>(lParam));
    if (jsonPayload && m_webViewHost.IsReady()) {
        m_webViewHost.PostJsonMessage(*jsonPayload);
    }
    return 0;
}

void CMainDlg::OnDestroy() {
    if (m_bridge) {
        m_bridge->Shutdown();
        m_bridge.reset();
    }
    m_tcpClient.Shutdown();
    m_webViewHost.Shutdown();
    CDialogEx::OnDestroy();
}
