#pragma once
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeEntityShadowManager : public SeManagerBase
{
public:
    virtual ~SeEntityShadowManager() {} // 0x0054BD50
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0054C220
    virtual SE_RTTI *GetSE_RTTI() const; // 0x0054BC90
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0054BC90
    virtual SeManagerBase *GetManager() const; // 0x0054BCA0
    virtual int GetManagerListVisible(); // 0x0054BCC0
    virtual unsigned int GetMetaFileSerialise() const; // 0x0054BCD0
    virtual void SetMetaFileSerialise(unsigned int); // 0x0054BCE0
    virtual int OnOpen() { return 1; } // 0x0052CCC0
    virtual void OnDeleteObjects() {} // 0x0075B850
    virtual void OnClose() {} // 0x0075B850

    static SE_RTTI m_SE_RTTI;  // 0x00EACD58
    static SeEntityShadowManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A39C

    SeEntityShadowManager();  // 0x0054BC40
};
