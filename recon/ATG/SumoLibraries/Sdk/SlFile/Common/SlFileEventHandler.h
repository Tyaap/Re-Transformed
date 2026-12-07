#pragma once

class SlAsyncFileJob;

class SlFileEventHandler
{
public:
    virtual ~SlFileEventHandler() {} // 0x006FDDF0
    virtual void OnEvent(SlAsyncFileJob*) {} // 0x0068CB30
};
