#pragma once
#include "SeParticle/Common/SeParticleAffector.h"

class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;

class SeInstanceParticleAffectorBasicNode : public SeInstanceParticleAffectorNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x005285D0
    virtual void OnDelete() override; // 0x005195A0
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00402D50
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00402D50
    virtual SeManagerBase * GetManager() const override; // 0x00402D60
    virtual int GetManagerListVisible() override; // 0x00402D80
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00402D90
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00402DA0

    SeInstanceParticleAffectorBasicNode() {}
    static SE_RTTI m_SE_RTTI;  // 0x00EA77D8
};
