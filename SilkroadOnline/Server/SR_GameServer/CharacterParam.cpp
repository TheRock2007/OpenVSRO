#include "SR_GameServer/GParamKeeper.h"
#include "ServerCommon/PoolObject.h"

// "CLAMP() ==> ..." names the original source file (line 301).
static const char s_szParamKeeperFile[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\GParamKeeper.cpp";

CChunkAllocatorST<CParamElementCategory> CParamElementCategory::s_Pool(NULL, 0, 500,
                                                                       "CParamElementCategory");

CChunkAllocatorST<CParam> CParam::s_Pool(NULL, 0, 500, "CParam");

// ---------------------------------------------------------------------------------------------
// CParamElementCategory

CParamElementCategory* CParamElementCategory::Create()
{
    CParamElementCategory* pCategory = s_Pool.Alloc();
    pCategory->m_bInUse = true;
    return pCategory;
}

void CParamElementCategory::Destroy(CParamElementCategory** ppCategory)
{
    if (*ppCategory)
    {
        if ((*ppCategory)->m_bInUse)
        {
            (*ppCategory)->m_bInUse = false;
            s_Pool.Free(*ppCategory);
        }
        *ppCategory = NULL;
    }
}

void CParamElementCategory::Release()
{
    if (m_bInUse)
    {
        m_bInUse = false;
        s_Pool.Free(this);
    }
    else
    {
        PoolObject_LogDoubleRelease("CParamElementCategory");
    }
}

void CParamElementCategory::Init(int nKind)
{
    m_nKind = nKind;
    if (m_mapElement.size())
        BSAssertFail();
    m_bDirty = 0;
    m_fValue = 0.0f;
}

void CParamElementCategory::Set(DWORD_PTR dwKey, float fValue)
{
    ParamElementMap::iterator it = m_mapElement.find(dwKey);
    if (it == m_mapElement.end())
    {
        PARAM_ELEMENT element;
        element.dwKey = dwKey;
        element.fValue = fValue;
        m_mapElement.insert(ParamElementMap::value_type(dwKey, element));
        m_bDirty = 1;
    }
    else
    {
        it->second.fValue = fValue;
        m_bDirty = 1;
    }
}

BYTE CParamElementCategory::Remove(DWORD_PTR dwKey)
{
    ParamElementMap::iterator it = m_mapElement.find(dwKey);
    if (it == m_mapElement.end())
        return 0;
    m_mapElement.erase(it);
    m_bDirty = 1;
    return (BYTE)(m_nKind + 1);
}

float CParamElementCategory::Calc()
{
    if (m_bDirty)
    {
        m_fValue = 0.0f;
        if (m_nKind == PARAM_CATEGORY_PERCENT)
            m_fValue = 100.0f;
        for (ParamElementMap::iterator it = m_mapElement.begin(); it != m_mapElement.end(); ++it)
        {
            if (m_nKind == PARAM_CATEGORY_PERCENT)
            {
                m_fValue = (float)(it->second.fValue * m_fValue / 100.0);
            }
            else if (m_nKind == PARAM_CATEGORY_MULTIPLY)
            {
                double dValue = it->second.fValue / 100.0 + 1.0;
                if (0.0f != m_fValue)
                    dValue = dValue * m_fValue;
                m_fValue = (float)dValue;
            }
            else
            {
                m_fValue = it->second.fValue + m_fValue;
            }
        }
        m_bDirty = 0;
    }
    return m_fValue;
}

float CParamElementCategory::Get(DWORD_PTR dwKey)
{
    ParamElementMap::iterator it = m_mapElement.find(dwKey);
    if (it == m_mapElement.end())
        return 0.0f;
    return it->second.fValue;
}

// ---------------------------------------------------------------------------------------------
// CParam

CParam* CParam::Create()
{
    CParam* pParam = s_Pool.Alloc();
    pParam->m_bInUse = true;
    return pParam;
}

void CParam::Destroy(CParam** ppParam)
{
    if (*ppParam)
    {
        if ((*ppParam)->m_bInUse)
        {
            (*ppParam)->m_bInUse = false;
            s_Pool.Free(*ppParam);
        }
        *ppParam = NULL;
    }
}

void CParam::Release()
{
    if (m_bInUse)
    {
        m_bInUse = false;
        s_Pool.Free(this);
    }
    else
    {
        PoolObject_LogDoubleRelease("CParam");
    }
}

void CParam::Init(WORD wID, float fMin, float fMax, float fBase, float fNeutral)
{
    m_fMin = fMin;
    m_bDirty = 0;
    m_wID = wID;
    m_fMax = fMax;
    m_fValue = fBase;
    m_fBase = fBase;
    m_fNeutral = fNeutral;
    for (int i = 0; i < PARAM_CATEGORY_COUNT; ++i)
        m_apCategory[i] = NULL;
}

void CParam::Reset()
{
    for (int i = 0; i < PARAM_CATEGORY_COUNT; ++i)
    {
        if (m_apCategory[i])
        {
            // STL_tree_EraseSubtree_443690_wrap (0x4B2D30)
            m_apCategory[i]->m_mapElement.clear();
            CParamElementCategory::Destroy(&m_apCategory[i]);
            m_apCategory[i] = NULL;
        }
    }
    m_wID = 0;
    m_mapLink.clear();
}

void CParam::SetModifier(int nKind, DWORD_PTR dwKey, float fValue)
{
    if (m_fNeutral == fValue)
        return;
    if (!m_apCategory[nKind])
    {
        CParamElementCategory* pCategory = CParamElementCategory::Create();
        m_apCategory[nKind] = pCategory;
        pCategory->Init(nKind);
    }
    m_apCategory[nKind]->Set(dwKey, fValue);
    m_bDirty = 1;
    UpdateLinks();
}

void CParam::AddLink(CParam* pTarget, int nKind)
{
    ParamLinkMap::iterator it = m_mapLink.find(pTarget);
    if (it == m_mapLink.end())
    {
        PARAM_LINK link;
        link.nKind = nKind;
        link.dw04 = 0;
        link.pTarget = pTarget;
        m_mapLink.insert(ParamLinkMap::value_type(pTarget, link));
    }
}

void CParam::UpdateLinks()
{
    for (ParamLinkMap::iterator it = m_mapLink.begin(); it != m_mapLink.end(); ++it)
    {
        float fValue = GetValue();
        it->second.pTarget->SetModifier(it->second.nKind, (DWORD_PTR)this, fValue);
    }
}

BYTE CParam::Remove(DWORD_PTR dwKey)
{
    BYTE bRemoved = 0;
    for (int i = 0; i < PARAM_CATEGORY_COUNT; ++i)
    {
        if (m_apCategory[i])
            bRemoved |= m_apCategory[i]->Remove(dwKey);
    }
    if (bRemoved)
    {
        m_bDirty = 1;
        if (m_mapLink.size() != 0)
        {
            Calc();
            UpdateLinks();
        }
    }
    return bRemoved;
}

void CParam::Calc()
{
    if (!m_bDirty)
        return;

    float afValue[PARAM_CATEGORY_COUNT];
    afValue[PARAM_CATEGORY_BASE] = 0.0f;
    afValue[PARAM_CATEGORY_RATE] = 0.0f;
    afValue[PARAM_CATEGORY_MULTIPLY] = 0.0f;
    afValue[PARAM_CATEGORY_PERCENT] = 100.0f;
    BOOL bAny = FALSE;
    for (int i = 0; i < PARAM_CATEGORY_COUNT; ++i)
    {
        if (m_apCategory[i])
        {
            afValue[i] = m_apCategory[i]->Calc();
            bAny = TRUE;
        }
    }
    if (!bAny)
    {
        m_bDirty = 0;
        m_fValue = m_fBase;
        return;
    }

    if (!m_apCategory[PARAM_CATEGORY_BASE])
        afValue[PARAM_CATEGORY_BASE] = m_fBase;
    float fValue = (float)((afValue[PARAM_CATEGORY_RATE] + 100.0) *
                           afValue[PARAM_CATEGORY_BASE] / 100.0);
    m_fValue = fValue;
    if (afValue[PARAM_CATEGORY_MULTIPLY] != 0.0f)
    {
        if (0.0f == fValue)
            m_fValue = afValue[PARAM_CATEGORY_MULTIPLY];
        else
            m_fValue = afValue[PARAM_CATEGORY_MULTIPLY] * fValue;
    }
    m_fValue = (float)(afValue[PARAM_CATEGORY_PERCENT] / 100.0 * m_fValue);

    if (m_fMax < m_fMin)
    {
        NetEngineLog(0x2000001,
                     "CLAMP() ==> min(%.3f) exceeded max(%.3f) value), File: %s, Line: %d",
                     (double)m_fMin, (double)m_fMax, s_szParamKeeperFile, 301);
        m_fValue = m_fMin;
    }
    if (m_fMin > m_fValue)
    {
        m_bDirty = 0;
        m_fValue = m_fMin;
    }
    else if (m_fMax > m_fValue)
    {
        m_bDirty = 0;
    }
    else
    {
        m_bDirty = 0;
        m_fValue = m_fMax;
    }
}

float CParam::GetBaseModifier(DWORD_PTR dwKey)
{
    if (!m_apCategory[PARAM_CATEGORY_BASE])
        return 0.0f;
    return m_apCategory[PARAM_CATEGORY_BASE]->Get(dwKey);
}
