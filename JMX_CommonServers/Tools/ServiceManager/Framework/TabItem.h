#pragma once

#include <windows.h>
#include <list>
#include <string>

// A tab of the console's tab window (CTabWindow, TabWindow.h) and of the later tab window the
// 2010 plugins carry (Plugins\Common\TabWindow2010.h): a plugin's or a page's window and its
// name (0x34 bytes, the same in both).
struct SM_TAB_ITEM
{
    RECT        rc;             // +0   header area, set when the strip is painted / laid out
    std::string strName;        // +10
    COLORREF    clrText;        // +2C
    HWND        hWnd;           // +30  the plugin window
};
C_ASSERT(FIELD_OFFSET(SM_TAB_ITEM, strName) == 0x10);
C_ASSERT(FIELD_OFFSET(SM_TAB_ITEM, clrText) == (sizeof(void*) == 8 ? 48 : 0x2C));
C_ASSERT(sizeof(SM_TAB_ITEM) == (sizeof(void*) == 8 ? 64 : 0x34));

typedef std::list<SM_TAB_ITEM*> SMTabItemList;

enum
{
    // Height of the tab strip (of one row of it in the 2010 tab window); the pages start one
    // pixel above its bottom.
    SMC_TAB_STRIP_HEIGHT    = 18,
};
