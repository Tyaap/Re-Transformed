#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeParticle/Common/SeParticleAffector.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionParticleAffectorBasicNode : public SeDefinitionParticleAffectorNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x005285F0
    virtual int OnCreate() override; // 0x00528740
    virtual void OnDelete() override; // 0x005198A0
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00402CF0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00402CF0
    virtual SeManagerBase * GetManager() const override; // 0x00402D00
    virtual int GetManagerListVisible() override; // 0x00402D20
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00402D30
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00402D40
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x005289F0
    virtual void ReflectAttributeChanges() override; // 0x00528720

    SeDefinitionParticleAffectorBasicNode() { m_forceMode = SlParticleAffectorForce_Gravity; m_unknown114[0] = 0xADADADAD; m_unknown114[1] = 0xADADADAD; m_unknown114[2] = 0xADADADAD; }
    static SE_RTTI m_SE_RTTI;  // 0x00EA3A10

    SlParticleAffectorForceMode m_forceMode; // +0x110
    unsigned int m_unknown114[3]; // +0x114
};
