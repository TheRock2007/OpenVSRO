#pragma once

#include <stdarg.h>
#include <string.h>
#include "BSLib/DB/Database.h"

// A Windows va_list uses DWORD slots on x86 and native eight-byte slots on AMD64.
class CDBArgStack
{
public:
    explicit CDBArgStack(size_t nDwords)
        : m_vec(nDwords ? nDwords : 1), m_nTop(m_vec.size())
    {
    }

    void Push(DWORD_PTR dw)
    {
        m_vec.at(--m_nTop) = dw;
    }

    void PushInt64(unsigned __int64 value)
    {
#ifdef _WIN64
        Push(value);
#else
        Push((DWORD)(value >> 32));
        Push((DWORD)value);
#endif
    }

    void PushDouble(double value)
    {
        unsigned __int64 bits;
        memcpy(&bits, &value, sizeof(bits));
        PushInt64(bits);
    }

    // Pushes the value of one column the way the original's switch does.
    void PushColumn(const DBColumnInfo& col, const BYTE* pData)
    {
        const BYTE* p = pData + col.nOffset;
        switch (col.nType)
        {
        case DBTYPE_INT64:
            {
                unsigned __int64 value;
                memcpy(&value, p, sizeof(value));
                PushInt64(value);
            }
            break;
        case DBTYPE_STRING:
            Push((DWORD_PTR)((const std::string*)p)->c_str());
            break;
        case DBTYPE_FLOAT:
            {
                double d = *(const float*)p;
                PushDouble(d);
            }
            break;
        case DBTYPE_TIMESTAMP:
            {
                const WORD* pw = (const WORD*)p;
                for (int i = 5; i >= 0; --i)
                    Push(pw[i]);
            }
            break;
        default:
            {
                DWORD dw = *(const DWORD*)p;
                if (col.nType == DBTYPE_SHORT)
                {
                    dw &= 0xFFFF;
                    if (dw & 0x8000)
                        dw |= 0xFFFF0000;
                }
                else if (col.nType == DBTYPE_BYTE)
                {
                    dw &= 0xFF;
                }
                Push(dw);
            }
            break;
        }
    }

    // Pushes a column group last column first.
    void PushColumns(const DBColumnVector& vec, const BYTE* pData)
    {
        for (DBColumnVector::const_reverse_iterator it = vec.rbegin(); it != vec.rend(); ++it)
            PushColumn(*it, pData);
    }

    va_list Args()
    {
        return (va_list)(&m_vec[0] + m_nTop);
    }

private:
    std::vector<DWORD_PTR> m_vec;
    size_t m_nTop;
};
