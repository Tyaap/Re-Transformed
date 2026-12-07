#pragma once
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeAnimationManager : public SeManagerBase
{
public:
    virtual ~SeAnimationManager() {} // 0x004F3B70
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x004F1520
    virtual SE_RTTI *GetSE_RTTI() const; // 0x004F3B10
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x004F3B10
    virtual SeManagerBase *GetManager() const; // 0x004F3B20
    virtual int GetManagerListVisible(); // 0x004F3B40
    virtual unsigned int GetMetaFileSerialise() const; // 0x004F3B50
    virtual void SetMetaFileSerialise(unsigned int); // 0x004F3B60
    virtual int OnOpen() { return 1; } // 0x0052CCC0
    virtual void OnDeleteObjects() {} // 0x0075B850
    virtual void OnClose() {} // 0x0075B850

    static SeAnimationManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3D0
    static SE_RTTI m_SE_RTTI;  // 0x00EA1D90

    SeAnimationManager();  // 0x004F3AF0
};
