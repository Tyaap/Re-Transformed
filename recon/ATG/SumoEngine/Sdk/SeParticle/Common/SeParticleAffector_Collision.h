#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SeParticle/Common/SeParticleAffector.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;
namespace SlSimdMath { class SlVector4; }

class SeDefinitionParticleAffectorCollisionNode : public SeDefinitionParticleAffectorNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x005191F0
    virtual int OnCreate() override; // 0x005195F0
    virtual void OnDelete() override; // 0x005198A0
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00402E00
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00402E00
    virtual SeManagerBase * GetManager() const override; // 0x00402E10
    virtual int GetManagerListVisible() override; // 0x00402E30
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00402E40
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00402E50
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00519910
    virtual void ReflectAttributeChanges() override; // 0x00519540

    SeDefinitionParticleAffectorCollisionNode();
    static SE_RTTI m_SE_RTTI;  // 0x00EA0968

    // SeDefinitionParticleAffectorCollisionNode();  // 0x00402DB0

    int m_shape; // +0x110
    int m_response; // +0x114
    float m_sphereRadius; // +0x118
    float m_unknown11C; // +0x11C
    SlSimdMath::SlVector4 m_planeRect; // +0x120
};

class SeManagerBase;

class SeInstanceParticleAffectorTurbulanceNode : public SeInstanceParticleAffectorNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00518B20
    virtual void OnDelete() override; // 0x005195A0
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00402F70
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00402F70
    virtual SeManagerBase * GetManager() const override; // 0x00402F80
    virtual int GetManagerListVisible() override; // 0x00402FA0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00402FB0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00402FC0

    SeInstanceParticleAffectorTurbulanceNode() {}
    static SE_RTTI m_SE_RTTI;  // 0x00EAA9B8
};
