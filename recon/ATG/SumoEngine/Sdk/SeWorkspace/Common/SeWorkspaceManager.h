#pragma once
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeWorkspaceManager : public SeManagerBase
{
public:
    virtual ~SeWorkspaceManager() {} // 0x00578B00
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x005791A0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00578AA0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00578AA0
    virtual SeManagerBase *GetManager() const; // 0x00578AB0
    virtual int GetManagerListVisible(); // 0x00578AD0
    virtual unsigned int GetMetaFileSerialise() const; // 0x00578AE0
    virtual void SetMetaFileSerialise(unsigned int); // 0x00578AF0
    virtual int OnOpen() { return 1; } // 0x0052CCC0
    virtual void OnDeleteObjects() {} // 0x0075B850
    virtual void OnClose() {} // 0x0075B850

    static SeManagerBase *ms_pSE_RTTI_SINGLETON;  // 0x00E9A424
    static SE_RTTI m_SE_RTTI;  // 0x00EBCBA8

    SeWorkspaceManager();  // 0x00578A80
};
