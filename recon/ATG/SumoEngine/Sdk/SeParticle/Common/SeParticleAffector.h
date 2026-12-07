#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlParticle/Common/SlParticleAffectorClasses.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionParticleAffectorNode : public SeDefinitionTransformNode
{
public:
    virtual ~SeDefinitionParticleAffectorNode(); // 0x00402B90
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00528CD0
    virtual int OnPostLoadResolve() override; // 0x005290F0
    virtual int OnCreatedObjectFromFile() override; // 0x00528AD0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00402B30
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00402B30
    virtual SeManagerBase * GetManager() const override; // 0x00402B40
    virtual int GetManagerListVisible() override; // 0x00402B60
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00402B70
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00402B80
    virtual void SetParent(const SePtr<SeGraphNode >&) override; // 0x005296A0
    virtual void OnRemovedFromGraph() override; // 0x005295C0
    virtual void OnAddedToGraph() override; // 0x005290E0
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x005295A0
    virtual void ReflectAttributeChanges(); // 0x00529110

    static SE_RTTI m_SE_RTTI;  // 0x00EAAC18
    void SetSystem(SeGraphNode *system) { if (m_pSystem != system) { m_pSystem = system; } }  // in line (the constructor's test-and-store of +0xF8); the name is descriptive

    SeDefinitionParticleAffectorNode();  // 0x00402AA0

    SlParticleAffectorTuning m_tuning; // +0xD0
    SeWeakPtr<SlDefinitionParticleAffector > m_pAffector; // +0xF0
    SeWeakPtr<SeGraphNode > m_pSystem; // +0xF8
    unsigned int m_styleBit; // +0x100
    unsigned int m_unknown104[3]; // +0x104
};

class SeManagerBase;

class SeInstanceParticleAffectorNode : public SeInstanceTransformNode
{
public:
    virtual ~SeInstanceParticleAffectorNode(); // 0x00402CB0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00528B50
    virtual SeOnGameResult OnGameStart(unsigned int) override; // 0x00402C30
    virtual int OnPostLoadResolve() override; // 0x00529840
    virtual int OnCreatedObjectFromFile() override; // 0x00528C40
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00402C50
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00402C50
    virtual SeManagerBase * GetManager() const override; // 0x00402C60
    virtual int GetManagerListVisible() override; // 0x00402C80
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00402C90
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00402CA0
    virtual void SetParent(const SePtr<SeGraphNode >&) override; // 0x005297D0
    virtual void RemoveFromGraph(unsigned int) override; // 0x0051F460
    virtual void OnRemovedFromGraph() override; // 0x00529140
    virtual void OnAddedToGraph() override; // 0x005297C0
    virtual void OnUpdatedWorldMatrix() override; // 0x00529160

    static SE_RTTI m_SE_RTTI;  // 0x00EB3D00
    void SetSystem(SeGraphNode *system) { if (m_pSystem != system) { m_pSystem = system; } }  // in line (the constructor's test-and-store of +0x170); the name is descriptive

    SeInstanceParticleAffectorNode();  // 0x00402BD0
    int FindAndAddToSystem();  // 0x00529720

    SeWeakPtr<SlInstanceParticleAffector > m_pAffector; // +0x160
    float m_scale; // +0x168
    int m_unknown16C; // +0x16C
    SeWeakPtr<SeGraphNode > m_pSystem; // +0x170
    unsigned int m_unknown178[2]; // +0x178
};
