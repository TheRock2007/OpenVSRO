#pragma once

#include "RefObjCommon.h"

// A CharacterData row: _RefObjCommon and _RefObjChar (RTTI RefObjChar : RefObjCommon, vftable
// 0x100A78CC, 1 slot: Parse; 0x23C bytes).
class RefObjChar : public RefObjCommon
{
public:
    // Inlined in the part loader 0x100323E0.
    RefObjChar() { m_wCanStore = 0; }

    // 0x100267B0: the common columns, then the _RefObjChar ones (the ten Except_N are read and
    // dropped).
    virtual bool Parse(CRefDataParser& parser);

public:
    DWORD       m_dwLvl;                // +1A8
    DWORD       m_dwCharGender;         // +1AC
    DWORD       m_dwMaxHP;              // +1B0
    DWORD       m_dwMaxMP;              // +1B4
    DWORD       m_adwUnused[6];         // +1B8 never written
    BYTE        m_byInventorySize;      // +1D0
    union
    {
        WORD        m_wCanStore;        // +1D2 CanStore_TID1..4 packed as REF_TYPEID
        REF_TYPEID  m_CanStore;
    };
    BYTE        m_byCanBeVehicle;       // +1D4
    BYTE        m_byCanControl;         // +1D5
    BYTE        m_byDamagePortion;      // +1D6
    WORD        m_wMaxPassenger;        // +1D8
    DWORD       m_dwAssocTactics;       // +1DC
    DWORD       m_dwPD;                 // +1E0
    DWORD       m_dwMD;                 // +1E4
    DWORD       m_dwPAR;                // +1E8
    DWORD       m_dwMAR;                // +1EC
    DWORD       m_dwER;                 // +1F0
    DWORD       m_dwBR;                 // +1F4
    DWORD       m_dwHR;                 // +1F8
    DWORD       m_dwCHR;                // +1FC
    DWORD       m_dwExpToGive;          // +200
    DWORD       m_dwCreepType;          // +204
    DWORD       m_dwKnockdown;          // +208
    DWORD       m_dwKO_RecoverTime;     // +20C
    DWORD       m_adwDefaultSkill[10];  // +210
    BYTE        m_byTextureType;        // +238
};

C_ASSERT(FIELD_OFFSET(RefObjChar, m_dwLvl) == (sizeof(void*) == 8 ? 472 : 0x1A8));
C_ASSERT(FIELD_OFFSET(RefObjChar, m_byInventorySize) == (sizeof(void*) == 8 ? 512 : 0x1D0));
C_ASSERT(FIELD_OFFSET(RefObjChar, m_wCanStore) == (sizeof(void*) == 8 ? 514 : 0x1D2));
C_ASSERT(FIELD_OFFSET(RefObjChar, m_wMaxPassenger) == (sizeof(void*) == 8 ? 520 : 0x1D8));
C_ASSERT(FIELD_OFFSET(RefObjChar, m_dwPD) == (sizeof(void*) == 8 ? 528 : 0x1E0));
C_ASSERT(FIELD_OFFSET(RefObjChar, m_adwDefaultSkill) == (sizeof(void*) == 8 ? 576 : 0x210));
C_ASSERT(FIELD_OFFSET(RefObjChar, m_byTextureType) == (sizeof(void*) == 8 ? 616 : 0x238));
C_ASSERT(sizeof(RefObjChar) == (sizeof(void*) == 8 ? 624 : 0x23C));
