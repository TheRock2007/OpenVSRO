#include "EngineCommon/MemPoolManager.h"

#ifdef SRO_CLIENT

#include "BSLib/BSDebug.h"
#include <limits.h>
#include <new>

// The manager's code is inline in IMemory.h; __FILE__ of the unit that expanded it.
static const char s_szIMemoryFileMgr[] = "D:\\vss-od\\JMX_Library\\EngineCommon/IMemory.h";

// 0xED7CD8
CMemPoolManager g_MemPoolManager;

CMemPoolManager::CMemPoolManager()
{
    m_nFlag = 0;
}

CMemPoolManager::~CMemPoolManager()
{
    ClearAll();
}

void* CMemPoolManager::Alloc(size_t nSize)
{
    const size_t prefix = sizeof(void*) == 8 ? 16 : 4;
    if (nSize > size_t(INT_MAX) - prefix) throw std::bad_alloc();
    const int nItemSize = int(nSize + prefix);
    CAllocPool* pPool;
    std::map<size_t, CAllocPool*>::iterator it = m_mapPool.find(nItemSize);
    if (it == m_mapPool.end())
    {
        // "CMEMPMGR"
        pPool = new CAllocPool(0x434D454D504D4752ui64, nItemSize, -1, m_nFlag, FALSE);
        pPool->m_nObjOffset = int(prefix);
        pPool->m_nObjSize2 = int(nSize);
        m_mapPool[nItemSize] = pPool;
    }
    else
    {
        pPool = it->second;
    }
    DWORD_PTR* p = static_cast<DWORD_PTR*>(pPool->Alloc());
    *p = (DWORD_PTR)pPool;
    return reinterpret_cast<BYTE*>(p) + prefix;
}

BOOL CMemPoolManager::Free(void* p)
{
    if (!p) return TRUE;
    const size_t prefix = sizeof(void*) == 8 ? 16 : 4;
    DWORD_PTR* pObj = reinterpret_cast<DWORD_PTR*>(static_cast<BYTE*>(p) - prefix);
    CAllocPool* pPool = (CAllocPool*)*pObj;
    if (!pPool)
    {
        if (!BSAssertDialog(905, s_szIMemoryFileMgr, "MemCacheConfer(%p)", p))
            __debugbreak();
        return FALSE;
    }
    pPool->CheckFree(pObj);
    pPool->ReleaseItem(pObj);
    return TRUE;
}

void CMemPoolManager::ClearAll()
{
    for (std::map<size_t, CAllocPool*>::iterator it = m_mapPool.begin(); it != m_mapPool.end();
         ++it)
    {
        if (it->second)
            delete it->second;
    }
    m_mapPool.clear();
}

// 0xB9C6B0
void* MemCacheAlloc(size_t nSize)
{
    return g_MemPoolManager.Alloc(nSize);
}

// 0xB96130
BOOL MemCacheFree(void* p)
{
    return g_MemPoolManager.Free(p);
}

#endif  // SRO_CLIENT
