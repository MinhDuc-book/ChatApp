#pragma once

#ifndef __AFXWIN_H__
#error "include 'pch.h' before including this file for PCH"
#endif

#include "resource.h"

class CChatCssApp : public CWinApp {
public:
    CChatCssApp();

    BOOL InitInstance() override;

    DECLARE_MESSAGE_MAP()
};

extern CChatCssApp theApp;
