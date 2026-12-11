#pragma once

#include <map>
#include <stdexcept>
#include "BSLib/thread/SynchObject.h"

// Stable 32-bit correlation IDs for native pointers. IDs are never reused in one process,
// so a delayed reply cannot resolve to a newer object after a pooled address is recycled.
template <class T>
class CPointerTokenMap
{
public:
    CPointerTokenMap() : m_next(0) {}

    DWORD Register(T* pointer)
    {
        if (!pointer) return 0;
        CSingleLockBS lock(&m_lock, TRUE);
        typename std::map<T*, DWORD>::iterator found = m_reverse.find(pointer);
        if (found != m_reverse.end()) return found->second;
        if (m_next == MAXDWORD) throw std::overflow_error("Pointer correlation IDs exhausted");
        const DWORD token = ++m_next;
        m_forward.insert(std::make_pair(token, pointer));
        try { m_reverse.insert(std::make_pair(pointer, token)); }
        catch (...) { m_forward.erase(token); throw; }
        return token;
    }

    T* Find(DWORD token)
    {
        CSingleLockBS lock(&m_lock, TRUE);
        typename std::map<DWORD, T*>::iterator found = m_forward.find(token);
        return found == m_forward.end() ? NULL : found->second;
    }

    void Remove(T* pointer)
    {
        CSingleLockBS lock(&m_lock, TRUE);
        typename std::map<T*, DWORD>::iterator found = m_reverse.find(pointer);
        if (found != m_reverse.end())
        {
            m_forward.erase(found->second);
            m_reverse.erase(found);
        }
    }

    T* Take(DWORD token)
    {
        CSingleLockBS lock(&m_lock, TRUE);
        typename std::map<DWORD, T*>::iterator found = m_forward.find(token);
        if (found == m_forward.end()) return NULL;
        T* pointer = found->second;
        m_reverse.erase(pointer);
        m_forward.erase(found);
        return pointer;
    }

private:
    CCriticalSectionBS m_lock;
    DWORD m_next;
    std::map<DWORD, T*> m_forward;
    std::map<T*, DWORD> m_reverse;
};
