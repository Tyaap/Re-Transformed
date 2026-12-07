#pragma once
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class DynamicObjectManager : public SeManagerBase
{
public:
    virtual ~DynamicObjectManager(); // 0x00697970
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00697920
    virtual void OnDelete() override; // 0x0050CA90
    virtual int OnReset() override; // 0x0066F540
    virtual void OnPostUpdate() override; // 0x006979D0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x006978E0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x006978E0
    virtual SeManagerBase * GetManager() const override; // 0x00697950
    virtual int GetManagerListVisible() override; // 0x006978F0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00697900
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00697910
    virtual int OnOpen() override; // 0x006979B0
    virtual int OnDump() override; // 0x0066F550
    virtual void Close(); // 0x0075B850

    static DynamicObjectManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3E8
    static SE_RTTI m_SE_RTTI;  // 0x00EB9040

    DynamicObjectManager();  // 0x00697870 [fp-callees]
    void Enable(unsigned int);  // 0x00697940

    unsigned int m_enabled; // +0xD0
};
