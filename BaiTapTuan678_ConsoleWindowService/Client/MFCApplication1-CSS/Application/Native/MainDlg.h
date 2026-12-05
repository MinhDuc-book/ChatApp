#pragma once

#include "resource.h"
#include "TcpChatClient.h"
#include "../Integration/WebBridge.h"
#include "../Integration/WebViewHost.h"

#include <memory>

class CMainDlg : public CDialogEx {
public:
    explicit CMainDlg(CWnd* pParent = nullptr);

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_MAIN_DIALOG };
#endif

protected:
    void DoDataExchange(CDataExchange* pDX) override;
    BOOL OnInitDialog() override;
    BOOL PreTranslateMessage(MSG* pMsg) override;

    afx_msg void OnPaint();
    afx_msg HCURSOR OnQueryDragIcon();
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnGetMinMaxInfo(MINMAXINFO* lpMMI);
    afx_msg void OnDestroy();
    afx_msg LRESULT OnWebEvent(WPARAM wParam, LPARAM lParam);

    DECLARE_MESSAGE_MAP()

private:
    HICON m_hIcon = nullptr;
    TcpChatClient m_tcpClient;
    WebViewHost m_webViewHost;
    std::unique_ptr<WebBridge> m_bridge;
};
