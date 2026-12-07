#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SeParticle/Common/SeParticleAffector.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;
namespace SlSimdMath { class SlVector4; }

class SeDefinitionParticleAffectorTurbulanceNode : public SeDefinitionParticleAffectorNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00518B40
    virtual int OnCreate() override; // 0x00518DF0
    virtual void OnDelete() override; // 0x005198A0
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00402F10
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00402F10
    virtual SeManagerBase * GetManager() const override; // 0x00402F20
    virtual int GetManagerListVisible() override; // 0x00402F40
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00402F50
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00402F60
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x005190F0
    virtual void ReflectAttributeChanges() override; // 0x00518DA0

    SeDefinitionParticleAffectorTurbulanceNode();
    static SE_RTTI m_SE_RTTI;  // 0x00E9C940

    // SeDefinitionParticleAffectorTurbulanceNode();  // 0x00402EC0

    SlSimdMath::SlVector4 m_magnitude; // +0x110
    SlSimdMath::SlVector4 m_frequency; // +0x120
    SlSimdMath::SlVector4 m_speed; // +0x130
    SlSimdMath::SlVector4 m_offset; // +0x140
};
