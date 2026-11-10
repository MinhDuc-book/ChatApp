
// MFCApplication1Dlg.h : header file
//

#pragma once
#include "resource.h"
#include <vector>
#include <atomic>
#include <memory>
#include <afxsock.h>
#include <map>

#define WM_TCP_MSG (WM_APP + 1)



// CMFCApplication1Dlg dialog
class CMFCApplication1Dlg : public CDialogEx
{
// Construction

public:
	CMFCApplication1Dlg(CWnd* pParent = nullptr);	// standard constructor
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	void OnEnterMessageOther();

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_MFCAPPLICATION1_DIALOG };
#endif
private:
	bool m_syncScrolling = false;
	SOCKET m_receiveSocket = INVALID_SOCKET;
	SOCKET m_sendSocket = INVALID_SOCKET;
	USHORT m_receivePort = 12226;
	CWinThread* m_pServerThread = nullptr;
	std::atomic<bool>  m_stopping{ false };
	std::map<CString, CString> m_peerIPs;

	void LoadChatToUI(CString friendName);
	CString MultipleString(CString str, int time);
	int CountWrapLines(const CString& text);
	bool RegisterAutoRun();

	static UINT TCPServerThread(LPVOID pParam);
	void StartServer();
	void StopServer();
	bool SendViaTCP(const CString& payload, CString &response);
	bool SendViaTCPAsync(const CString& payload);
	void HandleIncoming(const CString& message);
	std::vector<CString> ParseStringReceived(CString mess);
	int CountContinousLineOther(int componentId);
	void CMFCApplication1Dlg::ParseFriendItem(const CString& itemText, CString& baseName, bool& hasNewMsg, bool& isOnline);
	CString CMFCApplication1Dlg::FormatFriendItem(const CString& baseName, bool hasNewMsg, bool isOnline);

	void AppendChatMessage(const CString& sender, const CString& content, const CString& timeStr, bool isMe);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support
// Implementation
	HICON m_hIcon;
	// Generated message map functions
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnDestroy();
	DECLARE_MESSAGE_MAP()
public:
	CString m_currentUser;
	SOCKET  m_hSocket = INVALID_SOCKET; // Socket kết nối duy nhất tới Server
	HANDLE  m_hResponseEvent = NULL;    // Event đồng bộ khi gửi request
	CString m_lastResponse;
	CRichEditCtrl m_richChat;

	afx_msg void OnEnChangeRichedit21();
	afx_msg void OnEnChangeEditMessage();
	afx_msg void OnBnClickedButton1();
	afx_msg void OnEnChangeEdit1();
	afx_msg void OnLbnSelchangeListFriend();
	afx_msg void OnEnChangeEditMessageOther();

	// use to synchro scroll editbox
	afx_msg void OnVscrollMessageOther();
	afx_msg void OnVscrollMessageMe();

	// use to send and receive data from other process
	afx_msg LRESULT OnPipeMessage(WPARAM wParam, LPARAM lParam);

	afx_msg void OnEnChangeEditNotification();
	afx_msg void OnEnChangeRichedit22();
	afx_msg void OnStnClickedStaticNoti();
};
