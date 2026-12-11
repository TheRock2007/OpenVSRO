#include "CGFXMainFrame.h"
#include "CProcess.h"
#include "SGWndRuntimeClass.h"

const char* MsgStreamCurrentProcessName()
{
    const SGWndRuntimeClass* metadata = static_cast<const SGWndRuntimeClass*>(
        g_pMainFrame->m_pProcess->GetClassMetadataAddress());
    return metadata->pszName;
}
