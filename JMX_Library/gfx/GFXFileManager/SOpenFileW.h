#pragma once

#include <windows.h>

// SOpenFileW.h: one open file of the plain file system manager, the value of
// CWFileManager::m_openFiles (name ours; 0x10C bytes). Inserted by NewFileId 0x1000F8D1 (only nId
// set), filled by Open 0x1000F96C.

struct SOpenFileW
{
    DWORD   nId;            // +000 the handle value (NewFileId); CloseAllFiles 0x1000D794
    HANDLE  hFile;          // +004 CreateFileA handle
    char    szName[260];    // +008 the path after CWFileManager::m_szRoot
};

C_ASSERT(FIELD_OFFSET(SOpenFileW, hFile) == (sizeof(void*) == 8 ? 8 : 4));
C_ASSERT(FIELD_OFFSET(SOpenFileW, szName) == (sizeof(void*) == 8 ? 16 : 8));
C_ASSERT(sizeof(SOpenFileW) == (sizeof(void*) == 8 ? 280 : 0x10C));
