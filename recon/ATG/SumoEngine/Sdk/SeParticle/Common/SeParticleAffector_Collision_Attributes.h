#pragma once
#include "SeParticle/Common/SeParticleAffector.h"

class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;

class SeInstanceParticleAffectorCollisionNode : public SeInstanceParticleAffectorNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x005191D0
    virtual void OnDelete() override; // 0x005195A0
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00402E60
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00402E60
    virtual SeManagerBase * GetManager() const override; // 0x00402E70
    virtual int GetManagerListVisible() override; // 0x00402E90
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00402EA0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00402EB0

    static SE_RTTI m_SE_RTTI;  // 0x00E9B8A0
};
