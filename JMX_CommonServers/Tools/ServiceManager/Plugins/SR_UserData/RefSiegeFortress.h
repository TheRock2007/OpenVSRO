#pragma once

#include <windows.h>
#include <string>

class CRefDataParser;

// A SiegeFortress row (RTTI RefSiegeFortress, vftable 0x100A790C, 1 slot: Parse; 0xC0 bytes).
class RefSiegeFortress
{
public:
    // 0x1002AA10
    RefSiegeFortress();

    // 0x10027E90
    virtual bool Parse(CRefDataParser& parser);

    DWORD GetRefDataKey() const { return m_dwFortressID; }

public:
    BYTE        m_byService;                // +4
    DWORD       m_dwFortressID;             // +8
    std::string m_strCodeName128;           // +C
    std::string m_strName;                  // +28
    std::string m_strNameID128;             // +44
    std::string m_strLinkedTeleportCodeName;// +60
    BYTE        m_byScale;                  // +7C
    WORD        m_wMaxAdmission;            // +7E
    BYTE        m_byMaxGuard;               // +80
    BYTE        m_byMaxBarricade;           // +81
    WORD        m_wTaxTargets;              // +82
    DWORD       m_dwRequestFee;             // +84
    std::string m_strCrestPath128;          // +88
    std::string m_strRequestNPCName128;     // +A4
};

C_ASSERT(FIELD_OFFSET(RefSiegeFortress, m_dwFortressID) == (sizeof(void*) == 8 ? 12 : 0x8));
C_ASSERT(FIELD_OFFSET(RefSiegeFortress, m_strCodeName128) == (sizeof(void*) == 8 ? 16 : 0xC));
C_ASSERT(FIELD_OFFSET(RefSiegeFortress, m_byScale) == (sizeof(void*) == 8 ? 144 : 0x7C));
C_ASSERT(FIELD_OFFSET(RefSiegeFortress, m_wMaxAdmission) == (sizeof(void*) == 8 ? 146 : 0x7E));
C_ASSERT(FIELD_OFFSET(RefSiegeFortress, m_wTaxTargets) == (sizeof(void*) == 8 ? 150 : 0x82));
C_ASSERT(FIELD_OFFSET(RefSiegeFortress, m_strCrestPath128) == (sizeof(void*) == 8 ? 160 : 0x88));
C_ASSERT(sizeof(RefSiegeFortress) == (sizeof(void*) == 8 ? 224 : 0xC0));
