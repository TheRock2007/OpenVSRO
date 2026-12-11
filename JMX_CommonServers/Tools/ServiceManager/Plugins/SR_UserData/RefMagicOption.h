#pragma once

#include <windows.h>
#include <string>
#include <vector>

class CRefDataParser;

// A MagicOption row, _RefMagicOpt (RTTI RefMagicOption, vftable 0x100A78F4, 1 slot: Parse;
// 0x208 bytes).
class RefMagicOption
{
public:
    // 0x1002A8E0
    RefMagicOption();

    // 0x10027AE0: the columns, then empties the two lists.
    virtual bool Parse(CRefDataParser& parser);

    DWORD GetRefDataKey() const { return m_dwID; }

public:
    BYTE                m_byService;                // +4
    DWORD               m_dwID;                     // +8
    std::string         m_strMOptName128;           // +C
    std::string         m_strAttrType;              // +28
    DWORD               m_dwMLevel;                 // +44
    float               m_fProb;                    // +48
    DWORD               m_dwWeight;                 // +4C
    DWORD               m_adwParam[16];             // +50
    DWORD               m_adwExcFunc[6];            // +90
    std::string         m_astrAvailItemGroup[10];   // +A8
    DWORD               m_adwReqClass[10];          // +1C0
    std::vector<DWORD>  m_vecList1;                 // +1E8 emptied by Parse, never filled
    std::vector<DWORD>  m_vecList2;                 // +1F8 emptied by Parse, never filled
};

C_ASSERT(FIELD_OFFSET(RefMagicOption, m_dwID) == (sizeof(void*) == 8 ? 12 : 0x8));
C_ASSERT(FIELD_OFFSET(RefMagicOption, m_strAttrType) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(FIELD_OFFSET(RefMagicOption, m_dwMLevel) == (sizeof(void*) == 8 ? 80 : 0x44));
C_ASSERT(FIELD_OFFSET(RefMagicOption, m_adwParam) == (sizeof(void*) == 8 ? 92 : 0x50));
C_ASSERT(FIELD_OFFSET(RefMagicOption, m_adwExcFunc) == (sizeof(void*) == 8 ? 156 : 0x90));
C_ASSERT(FIELD_OFFSET(RefMagicOption, m_astrAvailItemGroup) == (sizeof(void*) == 8 ? 184 : 0xA8));
C_ASSERT(FIELD_OFFSET(RefMagicOption, m_adwReqClass) == (sizeof(void*) == 8 ? 504 : 0x1C0));
C_ASSERT(FIELD_OFFSET(RefMagicOption, m_vecList1) == (sizeof(void*) == 8 ? 544 : 0x1E8));
C_ASSERT(FIELD_OFFSET(RefMagicOption, m_vecList2) == (sizeof(void*) == 8 ? 568 : 0x1F8));
C_ASSERT(sizeof(RefMagicOption) == (sizeof(void*) == 8 ? 592 : 0x208));
