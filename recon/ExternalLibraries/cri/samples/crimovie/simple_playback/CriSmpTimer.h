#pragma once

class CriSmpTimer
{
public:
    virtual void Destroy() = 0;
    virtual void Start() = 0;
    virtual void Stop() = 0;
    virtual float GetElapsed() = 0;
    virtual void Print() = 0;
    virtual void GetTime(unsigned long long*, unsigned long long*) = 0;
    virtual ~CriSmpTimer() {} // 0x004DE850
};
