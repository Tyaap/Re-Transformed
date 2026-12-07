#pragma once
#include "ATG/SumoLibraries/Sdk/SlFile/Common/SlFileEventHandler.h"

class SlAsyncFileJob;

class NetworkLogFileEvent : public SlFileEventHandler
{
public:
    virtual void OnEvent(SlAsyncFileJob*) override; // 0x007F8F10
};

void RaceNetDebugPrintf(const char* format, ...);  // 0x006CA8D0
void NetworkLog_Write(const char* text);           // 0x007F8E20
