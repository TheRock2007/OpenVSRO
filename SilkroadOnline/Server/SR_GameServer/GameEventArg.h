#pragma once
#include <windows.h>
#include <string.h>
#include "BSLib/BSDebug.h"
#include "SR_GameServer/EventHandlers.h"

// The argument the game objects fire their events with (on the stack of CGame::RemoveObject,
// CGObj slots 172 and 217; 0x94 bytes, the vftable is CEventArg's): the values are packed into a
// 0x80-byte buffer. A write past the capacity or into a locked
// argument asserts and is done anyway.
class CGameEventArg : public CEventArg
{
public:
    CGameEventArg()
        : m_bWritten(0), m_bLocked(0), m_dwPos(0), m_dwCapacity(0x80), m_dwSize(0)
    {
        memset(m_abData, 0, sizeof(m_abData));
    }

    void WriteDWORD(DWORD dwValue)
    {
        if (m_dwPos + 4 > m_dwCapacity)
            BSAssertFail();
        if (m_bLocked == 1)
            BSAssertFail();
        m_bWritten = 1;
        *(DWORD*)(m_abData + m_dwPos) = dwValue;
        m_dwPos += 4;
        m_dwSize += 4;
    }

    void WriteBYTE(BYTE byValue)
    {
        if (m_dwPos + 1 > m_dwCapacity)
            BSAssertFail();
        if (m_bLocked == 1)
            BSAssertFail();
        m_bWritten = 1;
        m_abData[m_dwPos] = byValue;
        m_dwPos += 1;
        m_dwSize += 1;
    }

    // These arguments are local event data, never a network/file representation.
    template <class T>
    void WritePointer(T* pointer)
    {
        if (m_bLocked || m_dwPos + sizeof(pointer) > m_dwCapacity)
            BSAssertFailAndThrow();
        m_bWritten = 1;
        memcpy(m_abData + m_dwPos, &pointer, sizeof(pointer));
        m_dwPos += sizeof(pointer);
        m_dwSize += sizeof(pointer);
    }

    template <class T>
    void ReadPointer(T*& pointer)
    {
        Read(&pointer, sizeof(pointer));
    }

    // sub_4C0D10 (size in edi, argument in esi; the event handlers): the next nSize bytes. The
    // first read rewinds the written argument and locks it; an unwritten argument asserts and
    // reads nothing, a read past the capacity asserts and crashes.
    void Read(void* pDst, size_t nSize)
    {
        if (!m_bWritten)
        {
            BSAssertFail();
            return;
        }
        if (!m_bLocked)
        {
            m_dwPos = 0;
            m_bLocked = 1;
        }
        // Checked after the rewind of the first read (the binary checks before it and asserts
        // on every first read).
        if (m_dwPos + nSize > m_dwSize)
            BSAssertFail();
        if (m_dwPos + nSize > m_dwCapacity)
        {
            BSAssertFail();
            BS_CRASH();
        }
        memcpy(pDst, m_abData + m_dwPos, nSize);
        m_dwPos += nSize;
    }

    BYTE    m_bWritten;             // +04
    BYTE    m_bLocked;              // +05
    BYTE    m_abData[0x80];         // +06
    DWORD   m_dwPos;                // +88
    DWORD   m_dwCapacity;           // +8C
    DWORD   m_dwSize;               // +90
};

C_ASSERT(FIELD_OFFSET(CGameEventArg, m_abData) == (sizeof(void*) == 8 ? 10 : 0x06));

C_ASSERT(FIELD_OFFSET(CGameEventArg, m_dwPos) == (sizeof(void*) == 8 ? 140 : 0x88));

C_ASSERT(sizeof(CGameEventArg) == (sizeof(void*) == 8 ? 152 : 0x94));
