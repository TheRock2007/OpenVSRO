#include "SR_GameServer/InstanceItem.h"

void STORAGE_UPDATE_LIST::Reset()
{
    for (int i = 0; i < 16; ++i)
        anValue[i] = 0;
    nCount = 0;
}

STORAGE_UPDATE::STORAGE_UPDATE()
{
    Reset();
}

STORAGE_UPDATE::~STORAGE_UPDATE()
{
    m_vecSub.clear();
}

void STORAGE_UPDATE::Reset()
{
#ifdef _WIN64
    m_aLocalPointer[0] = m_aLocalPointer[1] = 0;
#endif
    m_byOperation = 0xFF;
    m_byMoveType = 6;
    m_by02 = 0xFF;
    m_bySlot = 0xFF;
    m_bySrcSlot = 0xFF;
    m_wCount = 0;
    m_List.Reset();
    m_dw114 = 0;
    m_dw118 = 0;
    m_by08 = 0xFF;
    m_dw0C = 0;
    m_w12 = 0;
    m_by14 = 0;
    m_dwGuildID = 0;
    m_pPC = NULL;
    m_pPC2 = NULL;
    m_vecSub.clear();
    for (int i = 0; i < 6; ++i)
        m_adwParam[i] = 0;
    m_nValue = 0;
    m_nItemSerial = 0;
    m_dw30 = 0;
    m_dwOwnerID = 0;
    m_byIndex = 0xFF;
}
