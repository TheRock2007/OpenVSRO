#pragma once

#include <windows.h>

#include "ServerFramework/WindowBase.h"
#include "Tools/ServiceManager/Plugins/Common/TabWindow2010.h"
#include "ScheduleControler.h"
#include "ScheduleLog.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

// The plugin's tab page (vftable 0x1007DAC8, 2 slots, 0x80294 bytes): a window "SR_Scheduler"
// holding the 2010 tab window (cyan selected header) with the pages "Schedule Controler" and
// "Schedule Log". Each page keeps its own table of message handlers.
class CMainWindow : public ServerFramework::CWindowBase
{
public:
    // 0x10001000
    CMainWindow();
    // 0x100010B0 (deleting 0x10001090)
    virtual ~CMainWindow();

    // 0x10001130: registers the window class "SR_Scheduler" (no cursor) and creates the window
    // (child of hParent), the tab window and the pages.
    bool Create(HINSTANCE hInstance, HWND hParent);
    // 0x10001250: the controler's handler of the opcode, else the log's. False when neither
    // has one.
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);           // 0x10001280 WM_SIZE
    LRESULT OnEraseBkgnd(WPARAM wParam, LPARAM lParam);     // 0x100012D0 WM_ERASEBKGND

public:
    CTabWindow          m_TabWindow;        // +70
    CScheduleControler  m_Controler;        // +124
    CScheduleLog        m_Log;              // +40214
};

C_ASSERT(FIELD_OFFSET(CMainWindow, m_TabWindow) == (sizeof(void*) == 8 ? 184 : 0x70));
C_ASSERT(FIELD_OFFSET(CMainWindow, m_Controler) == (sizeof(void*) == 8 ? 456 : 0x124));
C_ASSERT(FIELD_OFFSET(CMainWindow, m_Log) == (sizeof(void*) == 8 ? 525168 : 0x40214));
C_ASSERT(sizeof(CMainWindow) == (sizeof(void*) == 8 ? 1049672 : 0x80294));
