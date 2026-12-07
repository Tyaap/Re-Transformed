#pragma once
#include "SeNodeBase.h"
#include "SeCore/Common/SeCallback.h"

class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;

class SeManagedNode : public SeNodeBase
{
public:
    virtual ~SeManagedNode(); // 0x0050F8A0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual int RegisterNode(); // 0x0050F8E0
    virtual int UnRegisterNode(); // 0x0050F960
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x0050F840
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0050F840
    virtual SeManagerBase *GetManager() const; // 0x0050F850
    virtual int GetManagerListVisible(); // 0x0050F870
    virtual unsigned int GetMetaFileSerialise() const; // 0x0050F880
    virtual void SetMetaFileSerialise(unsigned int); // 0x0050F890

    static SE_RTTI m_SE_RTTI;  // 0x00EB9C20

    SeManagedNode();  // 0x0050F810
    // ~SeManagedNode();  // 0x0050F830
};
