#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeGiDefinitionVolume : public SeDefinitionTransformNode
{
public:
    virtual ~SeGiDefinitionVolume() {} // 0x00512330
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) {} // 0x0079C370
    virtual SE_RTTI *GetSE_RTTI() const; // 0x005121E0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x005121E0
    virtual SeManagerBase *GetManager() const; // 0x005121F0
    virtual int GetManagerListVisible(); // 0x00512210
    virtual unsigned int GetMetaFileSerialise() const; // 0x00512220
    virtual void SetMetaFileSerialise(unsigned int); // 0x00512230
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00513270

    static SE_RTTI m_SE_RTTI;  // 0x00EA6738

    SeGiDefinitionVolume();  // 0x005121A0
};
