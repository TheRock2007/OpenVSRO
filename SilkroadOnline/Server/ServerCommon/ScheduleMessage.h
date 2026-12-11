#pragma once

#include "BSNet/Msg.h"
#include "BSLib/NewSchedule/ScheduleManager.h"

// Schedule notifications serialize fields individually; std::string storage stays local.
inline BOOL ReadScheduleNotification(CMsg* message, NewSchedule::sScheduleInfo& info)
{
    if (!message) return FALSE;
    message->Read(info.dwGroupID);
    message->Read(info.dwScheduleID);
    message->Read(info.dwBegin);
    message->Read(info.dwEnd);
    message->Read(info.bBegin);
    *message >> info.strDefine;
    return TRUE;
}
