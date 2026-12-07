#pragma once

namespace SumoNet {
class NetCallback
{
public:
    void Invoke(void *data);  // 0x00481A60
    void Call(void *data);  // 0x00475B80
    void Invoke(void *data, bool ioFailure, unsigned long long call);  // 0x00481A60
    typedef void (__thiscall *HandlerFn)(void *object, void *data);

    char m_unknown0[0xC];
    void * m_pObject; // +0xC
    HandlerFn m_pfnHandler; // +0x10
};
}
