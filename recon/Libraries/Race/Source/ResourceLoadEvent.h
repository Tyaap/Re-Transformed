#pragma once
#include "ATG/SumoLibraries/Sdk/SlFile/Common/SlFileEventHandler.h"

class SlAsyncFileJob;

class ResourceLoadEvent : public SlFileEventHandler
{
public:
    virtual void OnEvent(SlAsyncFileJob*) override; // 0x00817B30
};
