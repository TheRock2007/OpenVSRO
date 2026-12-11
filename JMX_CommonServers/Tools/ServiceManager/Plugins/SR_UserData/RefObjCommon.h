#pragma once

#include <windows.h>
#include <string>

class CRefDataParser;

// The six type columns of a _RefObjCommon row packed into a WORD (RefObjCommon +6). The same
// packing is RefObjChar::m_CanStore (+0x1D2), with the first two bits left at 0.
struct REF_TYPEID
{
    WORD    CashItem    : 1;    // bit 0
    WORD    Bionic      : 1;    // bit 1
    WORD    TID1        : 3;    // bits 2-4  (3: item)
    WORD    TID2        : 2;    // bits 5-6
    WORD    TID3        : 4;    // bits 7-10
    WORD    TID4        : 5;    // bits 11-15
};
C_ASSERT(sizeof(REF_TYPEID) == 2);

// A _RefObjCommon row of ItemData / CharacterData (RTTI RefObjCommon, vftable 0x100A78C4, 1 slot:
// Parse; 0x1A8 bytes, no virtual destructor). The fields are the columns of the text file in
// order; their names are the columns'.
class RefObjCommon
{
public:
    // 0x10032840
    RefObjCommon();

    // 0x10026190: the _RefObjCommon columns of the row; false when a column is missing.
    virtual bool Parse(CRefDataParser& parser);

    // Key of the manager's map.
    DWORD GetRefDataKey() const { return m_dwID; }

public:
    BYTE        m_byService;            // +4
    union
    {
        WORD        m_wTypeID;          // +6
        REF_TYPEID  m_TypeID;
    };
    DWORD       m_dwID;                 // +8
    std::string m_strCodeName128;       // +C
    std::string m_strObjName128;        // +28
    std::string m_strOrgObjCodeName128; // +44
    void*       m_pOrgObj;              // +60  set to NULL by Parse, never used
    std::string m_strNameStrID128;      // +64  key of the text tables (TextDataName)
    std::string m_strDescStrID128;      // +80
    DWORD       m_dwDecayTime;          // +9C
    BYTE        m_byCountry;            // +A0
    DWORD       m_dwRarity;             // +A4  2: rare (SOX)
    BYTE        m_byCanTrade;           // +A8
    BYTE        m_byCanSell;            // +A9
    BYTE        m_byCanBuy;             // +AA
    BYTE        m_byCanBorrow;          // +AB
    BYTE        m_byCanDrop;            // +AC
    BYTE        m_byCanPick;            // +AD
    BYTE        m_byCanRepair;          // +AE
    BYTE        m_byCanRevive;          // +AF
    BYTE        m_byCanUse;             // +B0
    BYTE        m_byCanThrow;           // +B1
    DWORD       m_dwPrice;              // +B4
    DWORD       m_dwCostRepair;         // +B8
    DWORD       m_dwCostRevive;         // +BC
    DWORD       m_dwCostBorrow;         // +C0
    DWORD       m_dwKeepingFee;         // +C4
    DWORD       m_dwSellPrice;          // +C8
    DWORD       m_dwReqLevelType1;      // +CC
    DWORD       m_dwReqLevel1;          // +D0
    DWORD       m_dwReqLevelType2;      // +D4
    DWORD       m_dwReqLevel2;          // +D8
    DWORD       m_dwReqLevelType3;      // +DC
    DWORD       m_dwReqLevel3;          // +E0
    DWORD       m_dwReqLevelType4;      // +E4
    DWORD       m_dwReqLevel4;          // +E8
    DWORD       m_dwMaxContain;         // +EC
    int         m_nRegionID;            // +F0
    int         m_nDir;                 // +F4
    int         m_nOffsetX;             // +F8
    int         m_nOffsetY;             // +FC
    int         m_nOffsetZ;             // +100
    int         m_nSpeed1;              // +104
    int         m_nSpeed2;              // +108
    int         m_nScale;               // +10C
    int         m_nBCHeight;            // +110
    int         m_nBCRadius;            // +114
    DWORD       m_dwEventID;            // +118
    std::string m_strAssocFileObj128;   // +11C
    std::string m_strAssocFileDrop128;  // +138
    std::string m_strAssocFileIcon128;  // +154
    std::string m_strAssocFile1_128;    // +170
    std::string m_strAssocFile2_128;    // +18C
};

C_ASSERT(FIELD_OFFSET(RefObjCommon, m_byService) == (sizeof(void*) == 8 ? 8 : 0x4));
C_ASSERT(FIELD_OFFSET(RefObjCommon, m_wTypeID) == (sizeof(void*) == 8 ? 10 : 0x6));
C_ASSERT(FIELD_OFFSET(RefObjCommon, m_dwID) == (sizeof(void*) == 8 ? 12 : 0x8));
C_ASSERT(FIELD_OFFSET(RefObjCommon, m_strCodeName128) == (sizeof(void*) == 8 ? 16 : 0xC));
C_ASSERT(FIELD_OFFSET(RefObjCommon, m_strObjName128) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(FIELD_OFFSET(RefObjCommon, m_pOrgObj) == (sizeof(void*) == 8 ? 112 : 0x60));
C_ASSERT(FIELD_OFFSET(RefObjCommon, m_strNameStrID128) == (sizeof(void*) == 8 ? 120 : 0x64));
C_ASSERT(FIELD_OFFSET(RefObjCommon, m_dwDecayTime) == (sizeof(void*) == 8 ? 184 : 0x9C));
C_ASSERT(FIELD_OFFSET(RefObjCommon, m_dwRarity) == (sizeof(void*) == 8 ? 192 : 0xA4));
C_ASSERT(FIELD_OFFSET(RefObjCommon, m_dwPrice) == (sizeof(void*) == 8 ? 208 : 0xB4));
C_ASSERT(FIELD_OFFSET(RefObjCommon, m_dwEventID) == (sizeof(void*) == 8 ? 308 : 0x118));
C_ASSERT(FIELD_OFFSET(RefObjCommon, m_strAssocFileObj128) == (sizeof(void*) == 8 ? 312 : 0x11C));
C_ASSERT(FIELD_OFFSET(RefObjCommon, m_strAssocFile2_128) == (sizeof(void*) == 8 ? 440 : 0x18C));
C_ASSERT(sizeof(RefObjCommon) == (sizeof(void*) == 8 ? 472 : 0x1A8));
