#pragma once
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeTimeLineManager : public SeManagerBase
{
public:
    virtual ~SeTimeLineManager() {} // 0x00576880
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00573560
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00576820
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00576820
    virtual SeManagerBase *GetManager() const; // 0x00576830
    virtual int GetManagerListVisible(); // 0x00576850
    virtual unsigned int GetMetaFileSerialise() const; // 0x00576860
    virtual void SetMetaFileSerialise(unsigned int); // 0x00576870
    virtual int OnOpen() override; // 0x005768C0

    static SeTimeLineManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3B8
    static SE_RTTI m_SE_RTTI;  // 0x00EA6278

    SeTimeLineManager();  // 0x00576800
};
