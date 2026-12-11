#pragma once

#include <windows.h>

#include "ServerFramework/WindowBase.h"
#include "Tools/ServiceManager/Framework/TabWindow.h"
#include "UserControlWindow.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

class __single_inheritance CMainWindow;

// Handler of a division manager message: pMsg, or pMassive (pMsg NULL) for a massive message.
typedef void (CMainWindow::*PFN_UC_MSG_HANDLER)(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);
C_ASSERT(sizeof(PFN_UC_MSG_HANDLER) == (sizeof(void*) == 8 ? 8 : 4));

// The plugin's tab page (vftable 0x1006FBC8, 2 slots, 0x803D4 bytes): a window "UserControl"
// holding a tab window (cyan selected header) with the only page "UserControl", and the table of
// the handlers of the division manager's messages by opcode.
class CMainWindow : public ServerFramework::CWindowBase
{
public:
    // 0x10001000
    CMainWindow();
    // 0x100010D0 (deleting 0x100010B0)
    virtual ~CMainWindow();

    // 0x10001150: registers the window class "UserControl" (no cursor) and creates the window
    // (child of hParent), the tab window and the page.
    bool Create(HINSTANCE hInstance, HWND hParent);
    // 0x10001240: calls the handler of the opcode. False when it has none.
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);
    // 0x10001230 (CUserControl::Destroy): frees the users of the page.
    void ClearUsers();

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);           // 0x10001280 WM_SIZE
    LRESULT OnEraseBkgnd(WPARAM wParam, LPARAM lParam);     // 0x100012D0 WM_ERASEBKGND

    // Handlers of the division manager's messages (the page does the work).
    void OnQueryUserAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 0x100013D0
    void OnBanUserAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);     // 0x100013E0
    void OnIgnore(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);         // 0x100013F0

public:
    PFN_UC_MSG_HANDLER  m_aHandler[0xFFFF];     // +70
    CTabWindow          m_TabWindow;            // +4006C
    CUserControlWindow  m_Page;                 // +400FC
};

C_ASSERT(FIELD_OFFSET(CMainWindow, m_aHandler) == (sizeof(void*) == 8 ? 184 : 0x70));
C_ASSERT(FIELD_OFFSET(CMainWindow, m_TabWindow) == (sizeof(void*) == 8 ? 524464 : 0x4006C));
C_ASSERT(FIELD_OFFSET(CMainWindow, m_Page) == (sizeof(void*) == 8 ? 524696 : 0x400FC));
C_ASSERT(sizeof(CMainWindow) == (sizeof(void*) == 8 ? 1050176 : 0x803D4));
