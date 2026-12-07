#pragma once

class CriMvSoundInterface
{
public:
    virtual int Create(void*, unsigned int, unsigned int) = 0;
    virtual void Release() = 0;
    virtual int GetPcmFormat() = 0;
    virtual void SetCallback(void*, void*) = 0;
    virtual void SetCallbackGetSint16PcmData(void*, void*) = 0;
    virtual void Start() = 0;
    virtual void Stop() = 0;
    virtual int GetStatus() = 0;
    virtual void Pause(int) = 0;
    virtual void GetTime(unsigned long long*, unsigned long long*) = 0;
    virtual ~CriMvSoundInterface() {} // 0x004DDC40
};
