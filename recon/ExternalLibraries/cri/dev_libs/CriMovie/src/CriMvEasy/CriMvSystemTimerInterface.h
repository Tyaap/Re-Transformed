#pragma once

class CriMvSystemTimerInterface
{
public:
    virtual void Start() = 0;
    virtual void Stop() = 0;
    virtual void Pause(int) = 0;
    virtual void GetTime(unsigned long long*, unsigned long long*) = 0;
    virtual ~CriMvSystemTimerInterface() {} // 0x004DD730
};
