#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;
class SlInstanceParticleEmitter;
namespace SlSimdMath { class SlVector4; }

class SeInstanceParticleEmitterNode : public SeInstanceTransformNode
{
public:
    virtual ~SeInstanceParticleEmitterNode(); // 0x0051E430
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0051C3E0
    virtual int OnScheduledForDeletion() { return SeInstanceTransformNode::OnScheduledForDeletion(); } // 0x0044C030
    virtual void OnDelete() override; // 0x0051E4E0
    virtual SeOnGameResult OnGameStart(unsigned int) override; // 0x0051E470
    virtual int OnReset() override; // 0x0051E4A0
    virtual void OnTrigger() override; // 0x0051E670
    virtual int OnPostLoadResolve() override; // 0x0051F2B0
    virtual int OnCreatedObjectFromFile() override; // 0x0051C930
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0051E3D0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0051E3D0
    virtual SeManagerBase * GetManager() const override; // 0x0051E3E0
    virtual int GetManagerListVisible() override; // 0x0051E400
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0051E410
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0051E420
    virtual void SetParent(const SePtr<SeGraphNode >&) override; // 0x0051F3F0
    virtual void RemoveFromGraph(unsigned int) override; // 0x0051F460
    virtual void OnRemovedFromGraph() override; // 0x0051E4C0
    virtual void OnAddedToGraph() override; // 0x0051EF70
    virtual void OnUpdatedWorldMatrix() override; // 0x0051EA00

    static SE_RTTI m_SE_RTTI;  // 0x00EA4AB8

    SeInstanceParticleEmitterNode();  // 0x0051E2E0
    int FindAndAddToSystem();  // 0x0051E7E0
    void ReflectAttributeChanges();  // 0x0051E8B0

    SlSimdMath::SlVector4 m_scaleMul; // +0x160
    SlSimdMath::SlVector4 m_colourMul; // +0x170
    SlSimdMath::SlVector4 m_velocityMul; // +0x180
    float m_fLifeMul; // +0x190
    float m_fOffsetU; // +0x194
    float m_fOffsetV; // +0x198
    unsigned int m_unknown19C; // +0x19C
    int m_iSpawnRateChannel; // +0x1A0
    int m_iSpawnSpeedChannel; // +0x1A4
    unsigned int m_unknown1A8; // +0x1A8
    unsigned int m_unknown1AC; // +0x1AC
    SeWeakPtr<SeGraphNode > m_pSystemNode; // +0x1B0
    SeWeakPtr<SlInstanceParticleEmitter > m_pEmitter; // +0x1B8
    SlSimdMath::SlMatrix4 m_previousWorld; // +0x1C0
    float m_fSpawnRateModifier; // +0x200
    int m_iSpawnRateFlag; // +0x204
    unsigned int m_unknown208; // +0x208
    float m_fNoiseOffset; // +0x20C
};

#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SlParticleEmitterParams.h"
#include "SlCore/Common/SlStringT.h"

class SeDefinitionParticleStyleNode;
class SeInstanceNode;
class SlDefinitionParticleEmitter;

class SeDefinitionParticleEmitterNode : public SeDefinitionTransformNode
{
public:
    virtual ~SeDefinitionParticleEmitterNode() {} // 0x004029E0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0051C9C0
    virtual int OnCreate() override; // 0x0051F1C0
    virtual int OnScheduledForDeletion() override; // 0x0051E700
    virtual void OnDelete() override; // 0x0051F260
    virtual int OnPostLoadResolve() override; // 0x0051F720
    virtual void OnRemoveFromProject() override; // 0x00402A90
    virtual int OnCreatedObjectFromFile() override; // 0x0051C3A0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00402980
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00402980
    virtual SeManagerBase * GetManager() const override; // 0x00402990
    virtual int GetManagerListVisible() override; // 0x004029B0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x004029C0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x004029D0
    virtual void SetParent(const SePtr<SeGraphNode >&) override; // 0x0051F6A0
    virtual void OnRemovedFromGraph() override; // 0x0051F210
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x0051F740

    static SE_RTTI m_SE_RTTI;  // 0x00EBBB08

    // A new emitter definition: one spawn a second for one second, no limit on the number of spawns, the
    // default spawn shape, and no style or system yet. The 0xADADADAD words are never read before set.
    SeDefinitionParticleEmitterNode()  // 0x00402840
    {
        m_iSpawnRateChannel = -1;
        m_iSpawnSpeedChannel = -1;
        m_unknown178 = 0xADADADAD;
        m_unknown17C = 0xADADADAD;
        m_style = 0;
        m_uStyleHash = 0;
        m_pSystemNode = 0;
        m_unknown1BC = 0xADADADAD;
    }
    void ReflectAttributeChanges();  // 0x0051E720 [callgraph2]
    int FixupPointers();  // 0x0051F580

    SlParticleEmitterTimingParams m_timingParams; // +0xD0
    SlParticleEmitterSpawnParams m_spawnParams; // +0x100
    int m_iSpawnRateChannel; // +0x170
    int m_iSpawnSpeedChannel; // +0x174
    unsigned int m_unknown178; // +0x178
    unsigned int m_unknown17C; // +0x17C
    SeWeakPtr<SlDefinitionParticleEmitter > m_pEmitter; // +0x180
    SePtr<SeDefinitionParticleStyleNode > m_style; // +0x188
    SeWeakPtr<SeGraphNode > m_pSystemNode; // +0x190
    unsigned int m_uStyleHash; // +0x198
    SlStringT<char> m_styleName; // +0x19C
    unsigned int m_unknown1BC; // +0x1BC
};
