#pragma once

#include "BSNet/Msg.h"
#include "BSNet/Session.h"

// Local task-queue events: session IDs stay 32-bit. Only FILE_DONE carries a native pointer.
inline void WriteSessionEvent(CMsg* message, DWORD session, DWORD_PTR context)
{
    *message << session;
    if (message->GetOpcode() == SESSION_EVENT_FILE_DONE)
        *message << context;
    else
        *message << static_cast<DWORD>(context);
}

inline DWORD_PTR ReadSessionEventContext(CMsg* message)
{
    if (message->GetOpcode() == SESSION_EVENT_FILE_DONE)
    {
        DWORD_PTR context;
        *message >> context;
        return context;
    }
    DWORD context;
    *message >> context;
    return context;
}
