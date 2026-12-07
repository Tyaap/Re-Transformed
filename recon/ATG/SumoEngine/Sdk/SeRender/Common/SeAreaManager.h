#pragma once
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeAreaManager : public SeManagerBase
{
public:
    virtual ~SeAreaManager() {} // 0x0053E4E0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0053E980
    virtual SE_RTTI *GetSE_RTTI() const; // 0x0053E420
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0053E420
    virtual SeManagerBase *GetManager() const; // 0x0053E430
    virtual int GetManagerListVisible(); // 0x0053E450
    virtual unsigned int GetMetaFileSerialise() const; // 0x0053E460
    virtual void SetMetaFileSerialise(unsigned int); // 0x0053E470
    virtual int OnOpen() { return 1; } // 0x0052CCC0
    virtual void OnDeleteObjects() {} // 0x0075B850
    virtual void OnClose() {} // 0x0075B850

    static SE_RTTI m_SE_RTTI;  // 0x00EB6A30
    static SeAreaManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A394

    SeAreaManager();  // 0x0053E3E0
};
